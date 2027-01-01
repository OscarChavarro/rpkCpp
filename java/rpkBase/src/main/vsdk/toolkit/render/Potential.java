/**
Routines dealing with view potential
*/

package vsdk.toolkit.render;

import vsdk.toolkit.scene.FaceVisibilityTable;
import vsdk.toolkit.scene.DirectPotentialTable;
import java.util.ArrayList;

import vsdk.toolkit.common.logging.Logger;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.camera.CameraRaySampler;
import vsdk.toolkit.scene.Scene;
import vsdk.toolkit.environment.geometry.elements.Patch;

/**
In analogy with [SMIT1992] Smits, "Importance-driven Radiosity", SIGGRAPH '92, we
call the integral of potential over surface area "importance"
*/
public class Potential {
    /**
Updates directly received potential for all patches
*/
    public static void updateDirectPotential(Scene scene, boolean backfaceCulling, double epsilon) {
        final CameraRaySampler raySampler = new CameraRaySampler(scene.camera);
        FaceVisibilityBuffer target = new FaceVisibilityBuffer((int)scene.camera.getViewportXSize(), (int)scene.camera.getViewportYSize(), FaceIndexSample.background());
        SoftIds.renderVisibleFaces(scene, backfaceCulling, target, epsilon);
        long[] x = {target.getWidth()};
        long[] y = {target.getHeight()};

        long lostPixels = 0;

        // Build a table to convert a patch ID to the corresponding Patch
        int maximumPatchId = Patch.getNextId() - 1;
        Patch[] id2patch = new Patch[maximumPatchId + 1];
        for (int i = 0; i <= maximumPatchId; i++) {
            id2patch[i] = null;
        }
        for (int i = 0; scene.patchList != null && i < scene.patchList.size(); i++) {
            Patch patch = scene.patchList.get(i);
            id2patch[patch.getId()] = patch;
        }

        // Allocate space for an array to hold the new direct potential of the patches
        double[] newDirectImportance = new double[maximumPatchId + 1];
        for (int i = 0; i <= maximumPatchId; i++) {
            newDirectImportance[i] = 0.0;
        }

        // h and v are the horizontal resp. vertical distance between two
        // neighboring pixels on the screen at distance 1 from the eye
        double h = raySampler.getViewPlaneWidth() / (double)x[0];
        double v = raySampler.getViewPlaneHeight() / (double)y[0];
        double pixelArea = h * v;

        // Row j of the target counts from the bottom of the image
        for (long j = y[0] - 1; j >= 0; j--) {
            final double viewportY = (double)(y[0] - 1 - j) + 0.5;
            for (long i = 0; i < x[0]; i++) {
                final FaceIndexSample face = target.getSample((int)i, (int)j);
                long the_id = face.isBackground() ? 0 :
                    scene.getFace(face.getIndex()).getId() & 0xffffffL;

                if (the_id > 0 && the_id <= maximumPatchId) {
                    Vector3Dd pixDir = new Vector3Dd();

                    // Compute direction to center of pixel
                    pixDir = raySampler.generateDirection((double)i + 0.5, viewportY);

                    // Delta_importance = (cosine of the angle between the direction to
                    // the pixel and the viewing direction, over the distance from the
                    // eye point to the pixel) squared, times area of the pixel
                    double deltaImportance = raySampler.getFront().dotProduct(pixDir) / pixDir.dotProduct(pixDir);
                    deltaImportance *= deltaImportance * pixelArea;
                    newDirectImportance[(int)the_id] += deltaImportance;
                }
                else if (the_id > maximumPatchId) {
                    lostPixels++;
                }
            }
        }

        if (lostPixels > 0) {
            Logger.reportMessage(null, Logger.WARNING, "", String.format("%d lost pixels", lostPixels));
        }

        DirectPotentialTable directPotentials = scene.getDirectPotentials();
        double maximumPotential = 0.0;
        double maximumImportance = 0.0;
        for (int i = 1; i <= maximumPatchId; i++) {
            Patch patch = id2patch[i];

            if (patch != null) {
                final int faceIndex = patch.getFaceIndex();
                directPotentials.set(faceIndex, newDirectImportance[i] / patch.getArea());

                if (directPotentials.get(faceIndex) > maximumPotential) {
                    maximumPotential = directPotentials.get(faceIndex);
                }
                if (newDirectImportance[i] > maximumImportance) {
                    maximumImportance = newDirectImportance[i];
                }
            }
        }
        directPotentials.setMaximums(maximumPotential, maximumImportance);
    }

    private static void softUpdateDirectVisibility(Scene scene, boolean backfaceCulling, double epsilon) {
        long t = System.nanoTime();
        FaceVisibilityBuffer target = new FaceVisibilityBuffer((int)scene.camera.getViewportXSize(), (int)scene.camera.getViewportYSize(), FaceIndexSample.background());
        SoftIds.renderVisibleFaces(scene, backfaceCulling, target, epsilon);

        FaceVisibilityTable faceVisibility = scene.getFaceVisibility();
        for ( int i = 0; i < faceVisibility.getNumberOfFaces(); i++ ) {
            faceVisibility.setVisible(i, false);
        }
        for ( int y = 0; y < target.getHeight(); y++ ) {
            for ( int x = 0; x < target.getWidth(); x++ ) {
                final FaceIndexSample face = target.getSample(x, y);
                if ( !face.isBackground() ) {
                    faceVisibility.setVisible(face.getIndex(), true);
                }
            }
        }

        System.err.printf("Determining visible patches in software took %g sec\n",
            (double)((double)(System.nanoTime() - t) / 1000000000.0));
    }

    /**
Updates view visibility status of all patches
*/
    public static void updateDirectVisibility(Scene scene, boolean backfaceCulling, double epsilon) {
        Potential.softUpdateDirectVisibility(scene, backfaceCulling, epsilon);
    }
}
