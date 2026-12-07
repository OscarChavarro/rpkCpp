package vsdk.toolkit.render.jogl;

import vsdk.toolkit.environment.geometry.boundingVolumeHierarchy.AxisAlignedBoundingBox;
import vsdk.toolkit.environment.geometry.elements.FaceColorTable;
import com.jogamp.opengl.GL;
import com.jogamp.opengl.GL2;
import com.jogamp.opengl.glu.GLU;
import java.util.ArrayList;
import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.common.logging.Logger;
import vsdk.toolkit.environment.material.RendererConfiguration;
import vsdk.toolkit.options.RpkConfiguration;
import vsdk.toolkit.common.VSDK;
import vsdk.toolkit.common.linealAlgebra.Vector3Dd;
import vsdk.toolkit.render.jogl.visualDebugTools.GlutDebugState;
import vsdk.toolkit.scene.Camera;
import vsdk.toolkit.scene.RadianceMethod;
import vsdk.toolkit.scene.Scene;
import vsdk.toolkit.skin.RpkGeometry;
import vsdk.toolkit.environment.geometry.elements.Patch;
import vsdk.toolkit.common.color.toneMapping.ToneMap;
import vsdk.toolkit.common.color.toneMapping.ToneMappingContext;

public final class Opengl {
    private static final ThreadLocal<GL2> CURRENT_GL = new ThreadLocal<>();
    private static final GLU GLU_HELPER = new GLU();

    private static ToneMappingContext activeToneMapOptions = null;
    private static boolean openGlMissingToneMapWarningShown = false;

    private Opengl() {
    }

    public static void setCurrentGl(GL2 gl) {
        CURRENT_GL.set(gl);
    }

    private static GL2 gl() {
        return CURRENT_GL.get();
    }

    /**
    Java adaptation: the GL that the global OpenGL calls of the C++ port go
    to (the one of the drawable being displayed), or null outside a display
    */
    public static GL2 getCurrentGl() {
        return gl();
    }

    public static void openGlRenderClearWindow(Camera camera) {
        GL2 gl = gl();
        if ( gl == null || camera == null ) {
            return;
        }
        gl.glClearColor((float)camera.background.getR(), (float)camera.background.getG(), (float)camera.background.getB(), 0.0f); // OpenGL clears with float colors
        gl.glClearDepth(1.0);
        gl.glClear(GL.GL_COLOR_BUFFER_BIT | GL.GL_DEPTH_BUFFER_BIT);
    }

    public static void openGlRenderLine(Vector3Dd x, Vector3Dd y) {
        GL2 gl = gl();
        if ( gl == null || x == null || y == null ) {
            return;
        }

        gl.glDisable(GL2.GL_POLYGON_OFFSET_FILL);
        gl.glBegin(GL2.GL_LINES);
        gl.glVertex3d(x.x(), x.y(), x.z());
        gl.glVertex3d(y.x(), y.y(), y.z());
        gl.glEnd();
        gl.glEnable(GL2.GL_POLYGON_OFFSET_FILL);
        gl.glPolygonOffset(1.0f, 1.0f);
    }

    public static void openGlRenderSetColor(ColorRgb rgb, RpkConfiguration renderOptions) {
        GL2 gl = gl();
        if ( gl == null || rgb == null ) {
            return;
        }

        ColorRgb corrected = rgb;
        if ( activeToneMapOptions != null ) {
            corrected = ToneMap.toneMappingGammaCorrection(corrected, activeToneMapOptions);
        }
        else if ( !openGlMissingToneMapWarningShown ) {
            Logger.reportMessage(null, Logger.WARNING, "Opengl::openGlRenderSetColor", "Tone mapping context not set in active scene, using uncorrected color");
            openGlMissingToneMapWarningShown = true;
        }
        gl.glColor3d((double)corrected.getR(), (double)corrected.getG(), (double)corrected.getB());
    }

    public static void openGlRenderPolygonFlat(int numberOfVertices, Vector3Dd[] vertices) {
        GL2 gl = gl();
        if ( gl == null || vertices == null || numberOfVertices <= 0 ) {
            return;
        }
        gl.glBegin(GL2.GL_POLYGON);
        for ( int i = 0; i < numberOfVertices; i++ ) {
            gl.glVertex3d(vertices[i].x(), vertices[i].y(), vertices[i].z());
        }
        gl.glEnd();
    }

    public static void openGlRenderPolygonGouraud(int numberOfVertices, Vector3Dd[] vertices, ColorRgb[] verticesColors, RpkConfiguration renderOptions) {
        GL2 gl = gl();
        if ( gl == null || vertices == null || verticesColors == null || numberOfVertices <= 0 ) {
            return;
        }

        gl.glBegin(GL2.GL_POLYGON);
        for ( int i = 0; i < numberOfVertices; i++ ) {
            openGlRenderSetColor(verticesColors[i], renderOptions);
            gl.glVertex3d(vertices[i].x(), vertices[i].y(), vertices[i].z());
        }
        gl.glEnd();
    }

    private static void openGlRenderPatchFlat(Patch patch, ColorRgb color, RpkConfiguration renderOptions) {
        if ( patch == null ) {
            return;
        }
        openGlRenderSetColor(color, renderOptions);
        GL2 gl = gl();
        if ( gl == null ) {
            return;
        }

        int primitive = patch.getNumberOfVertices() == 3
            ? GL2.GL_TRIANGLES
            : (patch.getNumberOfVertices() == 4 ? GL2.GL_QUADS : GL2.GL_POLYGON);
        gl.glBegin(primitive);
        for ( int i = 0; i < patch.getNumberOfVertices(); i++ ) {
            gl.glVertex3d(patch.getVertices()[i].point.x(), patch.getVertices()[i].point.y(), patch.getVertices()[i].point.z());
        }
        gl.glEnd();
    }

    private static void openGlRenderPatchSmooth(Patch patch, RpkConfiguration renderOptions) {
        if ( patch == null ) {
            return;
        }
        GL2 gl = gl();
        if ( gl == null ) {
            return;
        }

        int primitive = patch.getNumberOfVertices() == 3
            ? GL2.GL_TRIANGLES
            : (patch.getNumberOfVertices() == 4 ? GL2.GL_QUADS : GL2.GL_POLYGON);
        gl.glBegin(primitive);
        for ( int i = 0; i < patch.getNumberOfVertices(); i++ ) {
            openGlRenderSetColor(patch.getVertices()[i].color, renderOptions);
            gl.glVertex3d(patch.getVertices()[i].point.x(), patch.getVertices()[i].point.y(), patch.getVertices()[i].point.z());
        }
        gl.glEnd();
    }

    public static void openGlRenderPatchOutline(Patch patch) {
        GL2 gl = gl();
        if ( gl == null || patch == null ) {
            return;
        }
        gl.glBegin(GL2.GL_LINE_LOOP);
        for ( int i = 0; i < patch.getNumberOfVertices(); i++ ) {
            gl.glVertex3d(patch.getVertices()[i].point.x(), patch.getVertices()[i].point.y(), patch.getVertices()[i].point.z());
        }
        gl.glEnd();
    }

    /**
    Renders the all the patches using default colors
    */
    public static void openGlRenderPatchCallBack(Patch patch, Camera camera, RpkConfiguration renderOptions, FaceColorTable faceColors) {
        if ( patch == null || camera == null || renderOptions == null ) {
            return;
        }

        if ( renderOptions.getRendererConfiguration().getShadingType() != RendererConfiguration.SHADING_TYPE_NOLIGHT ) {
            if ( renderOptions.isSmoothShading() ) {
                openGlRenderPatchSmooth(patch, renderOptions);
            }
            else {
                openGlRenderPatchFlat(patch, faceColors.get(patch.getFaceIndex()), renderOptions);
            }
        }

        if ( renderOptions.getRendererConfiguration().isWiresSet()
             && (patch.getNormal().dotProduct(camera.eyePosition) + patch.getPlaneConstant() > VSDK.EPSILON) ) {
            ColorRgb outlineColor = renderOptions.getRendererConfiguration().getWireColor();
            openGlRenderSetColor(outlineColor, renderOptions);
            openGlRenderPatchOutline(patch);
        }
    }

    public static void openGlRenderSetLineWidth(double width) {
        GL2 gl = gl();
        if ( gl == null ) {
            return;
        }
        gl.glLineWidth((float)width); // OpenGL has no double line width
    }

    public static void openGlRenderSetCamera(Camera camera, ArrayList<RpkGeometry> sceneGeometries, double epsilon) {
        GL2 gl = gl();
        if ( gl == null || camera == null ) {
            return;
        }

        openGlRenderClearWindow(camera);
        gl.glViewport(0, 0, camera.xSize, camera.ySize);

        RenderOpenGL.renderGetNearFar(camera, sceneGeometries, epsilon);

        gl.glMatrixMode(GL2.GL_PROJECTION);
        gl.glLoadIdentity();
        GLU_HELPER.gluPerspective(
            camera.verticalFov * 2.0,
            (double)camera.xSize / (double)camera.ySize,
            camera.near / 10.0,
            camera.far * 10.0);

        gl.glMatrixMode(GL2.GL_MODELVIEW);
        gl.glLoadIdentity();
        GLU_HELPER.gluLookAt(
            camera.eyePosition.x(), camera.eyePosition.y(), camera.eyePosition.z(),
            camera.lookPosition.x(), camera.lookPosition.y(), camera.lookPosition.z(),
            camera.upDirection.x(), camera.upDirection.y(), camera.upDirection.z());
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

    public static void openGlApplyDebugSceneRotation(Scene scene, GlutDebugState debugState, double epsilon) {
        GL2 gl = gl();
        if ( gl == null || debugState == null ) {
            return;
        }

        boolean hasRotation = debugState.angleAroundViewportU != 0.0 || debugState.angleAroundViewportV != 0.0;
        if ( !hasRotation ) {
            return;
        }

        Vector3Dd pivot = sceneRotationPivot(scene);
        Vector3Dd[] axisU = {new Vector3Dd()};
        Vector3Dd[] axisV = {new Vector3Dd()};
        viewportAxesInWorld(scene, axisU, axisV, epsilon);

        gl.glTranslated(pivot.x(), pivot.y(), pivot.z());
        gl.glRotated(debugState.angleAroundViewportU, axisU[0].x(), axisU[0].y(), axisU[0].z());
        gl.glRotated(debugState.angleAroundViewportV, axisV[0].x(), axisV[0].y(), axisV[0].z());
        gl.glTranslated(-pivot.x(), -pivot.y(), -pivot.z());
    }

    private static void openGlReallyRender(Scene scene, RadianceMethod radianceMethod, RpkConfiguration renderOptions, GlutDebugState debugState, double epsilon) {
        GL2 gl = gl();
        if ( gl == null ) {
            return;
        }

        gl.glPushMatrix();
        openGlApplyDebugSceneRotation(scene, debugState, epsilon);

        if ( radianceMethod != null ) {
            if ( RadianceHierarchyOpenGLRenderer.hierarchyView(scene) != null ) {
                RadianceHierarchyOpenGLRenderer.renderScene(scene, renderOptions, debugState);
            }
            else {
                System.err.println("OpenGL supports only rendering of radiance methods with an element hierarchy view");
                System.exit(1);
            }
        }
        else {
            for ( int i = 0; scene.patchList != null && i < scene.patchList.size(); i++ ) {
                openGlRenderPatchCallBack(scene.patchList.get(i), scene.camera, renderOptions, scene.getFaceColors());
            }
        }

        gl.glPopMatrix();
    }

    private static void openGlRenderRadiance(Scene scene, RadianceMethod radianceMethod, RpkConfiguration renderOptions, GlutDebugState debugState, double epsilon) {
        GL2 gl = gl();
        if ( gl == null ) {
            return;
        }

        if ( renderOptions.isSmoothShading() ) {
            gl.glShadeModel(GL2.GL_SMOOTH);
        }
        else {
            gl.glShadeModel(GL2.GL_FLAT);
        }

        openGlRenderSetCamera(scene.camera, scene.geometryList, epsilon);

        if ( renderOptions.isBackfaceCulling() ) {
            gl.glEnable(GL.GL_CULL_FACE);
        }
        else {
            gl.glDisable(GL.GL_CULL_FACE);
        }

        openGlReallyRender(scene, radianceMethod, renderOptions, debugState, epsilon);

        if ( renderOptions.getRendererConfiguration().isBoundingVolumeSet() ) {
            RenderOpenGL.renderBoundingBoxHierarchy(scene.camera, scene.geometryList, renderOptions);
        }

        if ( renderOptions.isDrawClusters() ) {
            RenderOpenGL.renderClusterHierarchy(scene.camera, scene.clusteredGeometryList, renderOptions);
        }
    }

    public static void openGlRenderScene(Scene scene, RadianceMethod radianceMethod, ToneMappingContext toneMapOptions, RpkConfiguration renderOptions, double epsilon, GlutDebugState debugState) {
        if ( scene == null ) {
            Logger.reportMessage(null, Logger.FATAL_ERROR, "Opengl::openGlRenderScene", "Scene not provided");
        }

        activeToneMapOptions = toneMapOptions;
        if ( toneMapOptions == null && !openGlMissingToneMapWarningShown ) {
            Logger.reportMessage(null, Logger.WARNING, "Opengl::openGlRenderScene", "Tone mapping context not provided, using uncorrected color");
            openGlMissingToneMapWarningShown = true;
        }

        openGlRenderSetLineWidth(renderOptions.getLineWidth());

        if ( !renderOptions.isRenderRayTracedImage() ) {
            openGlRenderRadiance(scene, radianceMethod, renderOptions, debugState, epsilon);
        }

        GL2 gl = gl();
        if ( gl != null ) {
            gl.glFinish();
        }

        activeToneMapOptions = null;
    }
}
