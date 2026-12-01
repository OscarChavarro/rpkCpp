package vsdk.toolkit.render.jogl.visualDebugTools;

import vsdk.toolkit.environment.geometry.boundingVolumeHierarchy.AxisAlignedBoundingBox;
import java.awt.event.MouseEvent;
import java.util.ArrayList;
import vsdk.toolkit.common.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.environment.geometry.element.Ray;
import vsdk.toolkit.common.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.elements.RayHitFlag;
import vsdk.toolkit.render.jogl.RadianceHierarchyOpenGLRenderer;
import vsdk.toolkit.render.jogl.RenderOpenGL;
import vsdk.toolkit.scene.Camera;
import vsdk.toolkit.scene.Scene;
import vsdk.toolkit.skin.RpkGeometry;
import vsdk.toolkit.environment.geometry.elements.Patch;
import vsdk.toolkit.environment.geometry.elements.RayExclusionSet;
import vsdk.toolkit.environment.geometry.elements.RpkRayHit;

public final class GlutDebugToolsMouseControl {
    private static final int DRAG_START_THRESHOLD_PIXELS = 3;
    private static final double DRAG_ROTATION_DEGREES_PER_PIXEL = 0.25;
    private static final double DRAG_DOLLY_VIEW_DISTANCE_FACTOR_PER_PIXEL = 0.01;
    private static final double DEGREES_TO_RADIANS = 3.14159265358979323846 / 180.0;

    private static boolean leftButtonDown = false;
    private static boolean rightButtonDown = false;
    private static boolean dragging = false;
    private static boolean pressWithShift = false;
    private static int activeDragButton = -1;
    private static int pressX = 0;
    private static int pressY = 0;
    private static int lastX = 0;
    private static int lastY = 0;

    private GlutDebugToolsMouseControl() {
    }

    private static boolean applyPatchSelection(int pickedPatchIndex, int[] selectedPatch) {
        if ( selectedPatch == null || selectedPatch.length == 0 ) {
            return false;
        }

        if ( pickedPatchIndex < 0 ) {
            if ( selectedPatch[0] == -1 ) {
                return false;
            }
            selectedPatch[0] = -1;
            return true;
        }

        if ( selectedPatch[0] == pickedPatchIndex ) {
            selectedPatch[0] = -1;
            return true;
        }

        selectedPatch[0] = pickedPatchIndex;
        return true;
    }

    private static void syncCameraToViewport(GlutDebugToolsModel model, double epsilon) {
        if ( model.scene == null || model.scene.camera == null ) {
            return;
        }
        if ( model.width <= 0 || model.height <= 0 ) {
            return;
        }

        Camera camera = model.scene.camera;
        if ( camera.xSize == model.width
             && camera.ySize == model.height
             && camera.pixelWidth > epsilon
             && camera.pixelHeight > epsilon ) {
            return;
        }

        camera.set(
            camera.eyePosition,
            camera.lookPosition,
            camera.upDirection,
            camera.fieldOfVision,
            model.width,
            model.height,
            camera.background, epsilon);
    }

    private static int clampCoord(int value, int maxExclusive) {
        if ( maxExclusive <= 0 ) {
            return 0;
        }
        if ( value < 0 ) {
            return 0;
        }
        if ( value >= maxExclusive ) {
            return maxExclusive - 1;
        }
        return value;
    }

    private static void clampSelectedHierarchyLevel(GlutDebugToolsModel model) {
        if ( model.selectedHierarchyLevel < 0 ) {
            model.selectedHierarchyLevel = 0;
        }
    }

    private static Vector3Dd sceneRotationPivot(Scene scene) {
        if ( scene == null ) {
            return new Vector3Dd(0.0, 0.0, 0.0);
        }

        if ( scene.clusteredRootGeometry != null && scene.clusteredRootGeometry.bounded ) {
            return scene.clusteredRootGeometry.boundingBox.centroid();
        }

        if ( scene.geometryList != null && !scene.geometryList.isEmpty() ) {
            AxisAlignedBoundingBox sceneBounds = AxisAlignedBoundingBox.empty();
            sceneBounds = RpkGeometry.listBounds(scene.geometryList, sceneBounds);
            return sceneBounds.centroid();
        }

        return new Vector3Dd(0.0, 0.0, 0.0);
    }

    private static void viewportAxesInWorld(Scene scene, Vector3Dd[] axisU, Vector3Dd[] axisV, double epsilon) {
        if ( axisU == null || axisV == null ) {
            return;
        }

        axisU[0] = new Vector3Dd(1.0, 0.0, 0.0);
        axisV[0] = new Vector3Dd(0.0, 1.0, 0.0);

        if ( scene == null || scene.camera == null ) {
            return;
        }

        Camera camera = scene.camera;

        Vector3Dd cameraU = new Vector3Dd();
        cameraU = camera.X;
        Vector3Dd cameraV = new Vector3Dd();
        cameraV = camera.Y;

        if ( cameraU.lengthSquared() < epsilon || cameraV.lengthSquared() < epsilon ) {
            Vector3Dd viewDirection = new Vector3Dd();
            viewDirection = camera.lookPosition.subtract(camera.eyePosition);
            if ( viewDirection.lengthSquared() < epsilon ) {
                return;
            }
            viewDirection = viewDirection.normalized(epsilon);

            Vector3Dd upDirection = new Vector3Dd();
            upDirection = camera.upDirection;
            if ( upDirection.lengthSquared() < epsilon ) {
                upDirection = new Vector3Dd(0.0, 0.0, 1.0);
            }
            else {
                upDirection = upDirection.normalized(epsilon);
            }

            cameraU = viewDirection.crossProduct(upDirection);
            if ( cameraU.lengthSquared() < epsilon ) {
                upDirection = new Vector3Dd(0.0, 1.0, 0.0);
                cameraU = viewDirection.crossProduct(upDirection);
            }
            if ( cameraU.lengthSquared() < epsilon ) {
                return;
            }

            cameraU = cameraU.normalized(epsilon);
            cameraV = viewDirection.crossProduct(cameraU);
        }

        if ( cameraU.lengthSquared() < epsilon || cameraV.lengthSquared() < epsilon ) {
            return;
        }

        cameraU = cameraU.normalized(epsilon);
        cameraV = cameraV.normalized(epsilon);
        axisU[0] = cameraU;
        axisV[0] = cameraV;
    }

    /** Returns the rotated vector (the vector itself when nothing is to be done) */
    private static Vector3Dd rotateVectorAroundAxis(Vector3Dd vector, Vector3Dd axis, double angleDegrees, double epsilon) {
        if ( vector == null || axis == null || axis.lengthSquared() < epsilon || angleDegrees == 0.0 ) {
            return vector;
        }

        final Matrix4x4d rotation = new Matrix4x4d().axisRotation(angleDegrees * DEGREES_TO_RADIANS, axis);
        return rotation.withoutTranslation().multiply(vector);
    }

    private static boolean dollyCameraAlongFront(GlutDebugToolsModel model, int deltaY, double epsilon) {
        if ( deltaY == 0 || model.scene == null || model.scene.camera == null ) {
            return false;
        }

        syncCameraToViewport(model, epsilon);

        Camera camera = model.scene.camera;
        Vector3Dd viewDirection = camera.lookPosition.subtract(camera.eyePosition);
        final double viewDistance = viewDirection.length();
        if ( viewDistance < epsilon ) {
            return false;
        }
        viewDirection = viewDirection.multiplyByInverse(viewDistance, epsilon);

        final double translationDistance =
            -(double)deltaY * viewDistance * DRAG_DOLLY_VIEW_DISTANCE_FACTOR_PER_PIXEL;
        if ( Math.abs(translationDistance) < epsilon ) {
            return false;
        }

        Vector3Dd translation = viewDirection.multiply(translationDistance);

        Vector3Dd newEyePosition = camera.eyePosition.add(translation);
        Vector3Dd newLookPosition = camera.lookPosition.add(translation);

        final int viewportWidth = model.width > 0 ? model.width : camera.xSize;
        final int viewportHeight = model.height > 0 ? model.height : camera.ySize;
        camera.set(
            newEyePosition,
            newLookPosition,
            camera.upDirection,
            camera.fieldOfVision,
            viewportWidth,
            viewportHeight,
            camera.background,
            epsilon);
        return true;
    }

    // Java adaptation: the C++ port changes the ray through a pointer; Java rays
    // are immutable, so the changed ray is returned
    private static Ray applyInverseDebugRotationToRay(GlutDebugToolsModel model, Ray ray, double epsilon) {
        if ( ray == null || model.debugState == null ) {
            return ray;
        }

        double angleAroundU = model.debugState.angleAroundViewportU;
        double angleAroundV = model.debugState.angleAroundViewportV;
        if ( angleAroundU == 0.0 && angleAroundV == 0.0 ) {
            return ray;
        }

        Vector3Dd pivot = sceneRotationPivot(model.scene);
        Vector3Dd[] axisU = {new Vector3Dd()};
        Vector3Dd[] axisV = {new Vector3Dd()};
        viewportAxesInWorld(model.scene, axisU, axisV, epsilon);

        Vector3Dd translatedOrigin = ray.getOrigin().subtract(pivot);
        translatedOrigin = rotateVectorAroundAxis(translatedOrigin, axisU[0], -angleAroundU, epsilon);
        translatedOrigin = rotateVectorAroundAxis(translatedOrigin, axisV[0], -angleAroundV, epsilon);
        ray = ray.withOrigin(pivot.add(translatedOrigin));

        ray = ray.withDirection(rotateVectorAroundAxis(ray.getDirection(), axisU[0], -angleAroundU, epsilon));
        ray = ray.withDirection(rotateVectorAroundAxis(ray.getDirection(), axisV[0], -angleAroundV, epsilon));
        ray = ray.withDirection(ray.getDirection().normalized(epsilon));
        return ray;
    }

    // Java adaptation: returns the ray the C++ port writes through its pointer
    private static Ray buildPickRay(GlutDebugToolsModel model, int x, int y, double epsilon) {
        Ray ray = new Ray();
        ray = ray.withOrigin(new Vector3Dd(0.0, 0.0, 0.0));
        ray = ray.withDirection(new Vector3Dd(0.0, 0.0, 1.0));

        if ( model.scene == null || model.scene.camera == null || model.width <= 0 || model.height <= 0 ) {
            return ray;
        }

        syncCameraToViewport(model, epsilon);

        Camera camera = model.scene.camera;
        RenderOpenGL.renderGetNearFar(camera, model.scene.geometryList, epsilon);

        double nearDistance = camera.near;
        if ( nearDistance < epsilon ) {
            if ( camera.viewDistance > epsilon ) {
                nearDistance = camera.viewDistance / 100.0;
            }
            else {
                nearDistance = 0.1;
            }
        }

        int pixelX = clampCoord(x, model.width);
        int pixelY = clampCoord(y, model.height);

        double normalizedU =
            (2.0 * (((double)pixelX + 0.5) / (double)model.width)) - 1.0;
        double normalizedV =
            (2.0 * (((double)pixelY + 0.5) / (double)model.height)) - 1.0;

        double nearPlaneU = normalizedU * camera.pixelWidthTangent * nearDistance;
        double nearPlaneV = normalizedV * camera.pixelHeightTangent * nearDistance;

        double uAtUnitDepth = nearPlaneU / nearDistance;
        double vAtUnitDepth = nearPlaneV / nearDistance;

        ray = ray.withOrigin(new Vector3Dd(camera.eyePosition.x(), camera.eyePosition.y(), camera.eyePosition.z()));
        ray = ray.withDirection(camera.Z.add(camera.X.multiply(uAtUnitDepth)).add(camera.Y.multiply(vAtUnitDepth)));
        ray = ray.withDirection(ray.getDirection().normalized(epsilon));

        return applyInverseDebugRotationToRay(model, ray, epsilon);
    }

    private static boolean pickPatchAtMousePosition(GlutDebugToolsModel model, int x, int y, int[] patchIndex, double epsilon) {
        if ( patchIndex == null || patchIndex.length == 0 ) {
            return false;
        }
        patchIndex[0] = -1;

        if ( model.scene == null || model.scene.patchList == null ) {
            return false;
        }

        Ray ray = buildPickRay(model, x, y, epsilon);

        ArrayList<PatchHitCandidate> hitCandidates = new ArrayList<>(model.scene.patchList.size());

        for ( int i = 0; i < model.scene.patchList.size(); i++ ) {
            Patch patch = model.scene.patchList.get(i);
            if ( patch == null ) {
                continue;
            }
            if ( RadianceHierarchyOpenGLRenderer.topLevelElement(model.scene, patch) == null ) {
                continue;
            }

            double[] maxDistance = new double[] {Double.MAX_VALUE};
            RpkRayHit hit = new RpkRayHit();
            final RayExclusionSet noExclusions = new RayExclusionSet();
            RpkRayHit intersection = patch.intersect(
                ray,
                epsilon,
                maxDistance,
                RayHitFlag.FRONT | RayHitFlag.BACK,
                hit,
                noExclusions);
            if ( intersection != null ) {
                boolean frontFacing = (hit.getFlags() & RayHitFlag.FRONT) != 0;
                hitCandidates.add(new PatchHitCandidate(i, maxDistance[0], frontFacing));
            }
        }

        if ( hitCandidates.isEmpty() ) {
            return false;
        }

        double nearestFrontDistance = Double.MAX_VALUE;
        int nearestFrontPatchIndex = -1;
        double nearestBackDistance = Double.MAX_VALUE;
        int nearestBackPatchIndex = -1;

        for ( int i = 0; i < hitCandidates.size(); i++ ) {
            PatchHitCandidate candidate = hitCandidates.get(i);
            if ( candidate.frontFacing ) {
                if ( candidate.distance < nearestFrontDistance ) {
                    nearestFrontDistance = candidate.distance;
                    nearestFrontPatchIndex = candidate.patchIndex;
                }
            }
            else if ( candidate.distance < nearestBackDistance ) {
                nearestBackDistance = candidate.distance;
                nearestBackPatchIndex = candidate.patchIndex;
            }
        }

        if ( nearestFrontPatchIndex >= 0 ) {
            patchIndex[0] = nearestFrontPatchIndex;
            return true;
        }

        if ( nearestBackPatchIndex < 0 ) {
            return false;
        }

        patchIndex[0] = nearestBackPatchIndex;
        return true;
    }

    /**
    Java adaptation: the shift state comes with the AWT event (glutGetModifiers
    in the C++ port), and the buttons and states are the AWT ones
    */
    public static boolean handleMouseButton(int button, int state, int x, int y, boolean shiftDown, GlutDebugToolsModel model, double epsilon) {
        final boolean isLeftButton = button == MouseEvent.BUTTON1;
        final boolean isRightButton = button == MouseEvent.BUTTON3;
        if ( !isLeftButton && !isRightButton ) {
            return false;
        }

        final int clampedX = clampCoord(x, model.width);
        final int clampedY = clampCoord(y, model.height);

        if ( state == MouseEvent.MOUSE_PRESSED ) {
            leftButtonDown = isLeftButton;
            rightButtonDown = isRightButton;
            activeDragButton = button;
            if ( isLeftButton ) {
                pressWithShift = shiftDown;
            }
            else {
                pressWithShift = false;
            }
            dragging = false;
            pressX = clampedX;
            pressY = clampedY;
            lastX = clampedX;
            lastY = clampedY;
            return false;
        }

        if ( state != MouseEvent.MOUSE_RELEASED ) {
            return false;
        }

        if ( isRightButton ) {
            if ( !rightButtonDown ) {
                return false;
            }
            rightButtonDown = false;
            if ( activeDragButton == MouseEvent.BUTTON3 ) {
                activeDragButton = -1;
                dragging = false;
            }
            return false;
        }

        if ( !leftButtonDown ) {
            return false;
        }

        leftButtonDown = false;
        final boolean shouldSelectPatch =
            !dragging
            && activeDragButton == MouseEvent.BUTTON1;
        if ( activeDragButton == MouseEvent.BUTTON1 ) {
            activeDragButton = -1;
            dragging = false;
        }

        if ( !shouldSelectPatch ) {
            return false;
        }
        if ( model.debugState == null ) {
            return false;
        }

        int[] patchIndex = new int[] {-1};
        if ( !pickPatchAtMousePosition(model, clampedX, clampedY, patchIndex, epsilon) ) {
            patchIndex[0] = -1;
        }

        // Java adaptation: the selection is changed in a holder and copied back
        int[] targetSelection = new int[] {model.debugState.primarySelectedPatch};
        final boolean isPrimarySelection = !pressWithShift;
        if ( pressWithShift ) {
            targetSelection[0] = model.debugState.selectedSelectedPatch;
        }

        if ( !applyPatchSelection(patchIndex[0], targetSelection) ) {
            return false;
        }
        if ( pressWithShift ) {
            model.debugState.selectedSelectedPatch = targetSelection[0];
        }
        else {
            model.debugState.primarySelectedPatch = targetSelection[0];
        }
        if ( isPrimarySelection ) {
            clampSelectedHierarchyLevel(model);
        }

        return true;
    }

    public static boolean handleMouseMotion(int x, int y, GlutDebugToolsModel model, double epsilon) {
        if ( activeDragButton != MouseEvent.BUTTON1
             && activeDragButton != MouseEvent.BUTTON3 ) {
            return false;
        }
        if ( activeDragButton == MouseEvent.BUTTON1
             && !leftButtonDown ) {
            return false;
        }
        if ( activeDragButton == MouseEvent.BUTTON3
             && !rightButtonDown ) {
            return false;
        }

        final int clampedX = clampCoord(x, model.width);
        final int clampedY = clampCoord(y, model.height);

        final int deltaX = clampedX - lastX;
        final int deltaY = clampedY - lastY;
        lastX = clampedX;
        lastY = clampedY;

        if ( deltaX == 0 && deltaY == 0 ) {
            return false;
        }

        if ( !dragging ) {
            final int fromPressX = (int)Math.abs((double)(clampedX - pressX));
            final int fromPressY = (int)Math.abs((double)(clampedY - pressY));
            if ( fromPressX >= DRAG_START_THRESHOLD_PIXELS || fromPressY >= DRAG_START_THRESHOLD_PIXELS ) {
                dragging = true;
            }
        }

        if ( !dragging ) {
            return false;
        }

        if ( activeDragButton == MouseEvent.BUTTON1 ) {
            if ( model.debugState == null ) {
                return false;
            }
            model.debugState.angleAroundViewportV -= (double)deltaX * DRAG_ROTATION_DEGREES_PER_PIXEL;
            model.debugState.angleAroundViewportU += (double)deltaY * DRAG_ROTATION_DEGREES_PER_PIXEL;
            return true;
        }

        return dollyCameraAlongFront(model, deltaY, epsilon);
    }
}
