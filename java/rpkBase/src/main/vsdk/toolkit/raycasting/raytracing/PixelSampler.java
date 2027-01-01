package vsdk.toolkit.raycasting.raytracing;

import vsdk.toolkit.common.color.ColorRgb;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.material.ScatteringComponent;
import vsdk.toolkit.render.sampling.PathRayType;
import vsdk.toolkit.render.sampling.PathVertex;
import vsdk.toolkit.raycasting.common.SimpleRaytracingPathNode;
import vsdk.toolkit.scene.RpkBackground;
import vsdk.toolkit.environment.camera.CameraRaySampler;
import vsdk.toolkit.scene.SceneQuery;
import vsdk.toolkit.scene.SceneQueryWorkspace;

public class PixelSampler extends Sampler {
    private double pixelX; // Viewport position of the upper left corner of the pixel
    private double pixelY;

    // Sample : newNode gets filled, others may change
    @Override
    public boolean
    sample(
        CameraRaySampler camera,
        SceneQuery sceneQuery,
        SceneQueryWorkspace sceneSceneQueryWorkspace,
        RpkBackground sceneBackground,
        SimpleRaytracingPathNode prevNode,
        SimpleRaytracingPathNode thisNode,
        SimpleRaytracingPathNode newNode,
        double x1,
        double x2,
        double epsilon,
        boolean doRR,
        int flags)
    {
        Vector3Dd dir = new Vector3Dd();

        // Pre-conditions: 1. thisNode == eye 2. prevNode == nullptr 3. SetPixel called

        // Sample direction
        dir = camera.generateDirection(pixelX + x1, pixelY + x2);
        double distPixel2 = dir.lengthSquared();
        double distPixel = Math.sqrt(distPixel2);
        dir = dir.multiplyByInverse((double)distPixel, epsilon);

        double cosPixel = Math.abs(camera.getFront().dotProduct(dir));

        final double pixelArea = camera.getViewPlaneWidth() / camera.getViewportXSize() *
            (camera.getViewPlaneHeight() / camera.getViewportYSize());
        double pdfDir = ((1.0 / pixelArea) * // 1 / Area pixel
                         (distPixel2 / cosPixel));  // Spherical angle measure

        // Determine ray type
        thisNode.setRayType(PathRayType.STARTS);
        newNode.inBsdf = thisNode.outBsdf; // The camera can be placed in a medium

        // Transfer
        if ( !sampleTransfer(sceneQuery, sceneSceneQueryWorkspace, sceneBackground, thisNode, newNode, dir, pdfDir, epsilon) ) {
            thisNode.setRayType(PathRayType.STOPS);
            return false;
        }

        // "Bsdf" in thisNode

        // Potential is one for all directions through a pixel
        thisNode.setBsdfEval(new ColorRgb(1.0, 1.0, 1.0));

        // Make sure evaluation of eye components always includes the diff ref.
        thisNode.bsdfComp.Clear();
        thisNode.bsdfComp.Fill(thisNode.getBsdfEval(), ScatteringComponent.REFLECTION_DIFFUSE);

        // Component propagation
        thisNode.setUsedComponents(0); // the eye...
        newNode.setAccUsedComponents((thisNode.getAccUsedComponents() | thisNode.getUsedComponents()));

        newNode.setAccumulatedRussianRouletteFactors(thisNode.getAccumulatedRussianRouletteFactors()); // No russian roulette

        return true;
    }

    // Set pixel : sets the current pixel. This pixel will be sampled
    public void SetPixel(CameraRaySampler defaultCamera, int nx, int ny, CameraRaySampler camera) {
        if ( camera == null ) {
            // Primary camera
            camera = defaultCamera;
        }

        pixelX = (double)nx;
        pixelY = (double)ny;
    }

    @Override
    public double
    evalPDF(
        CameraRaySampler camera,
        SimpleRaytracingPathNode thisNode,
        SimpleRaytracingPathNode newNode,
        double epsilon,
        int flags,
        double[] pdf,
        double[] pdfRR)
    {
        double dist2;
        double dist;
        double cosA;
        double cosB;
        double localPdf;
        Vector3Dd outDir = new Vector3Dd();

        // More efficient with extra params?
        outDir = newNode.hit.getPoint().subtract(thisNode.hit.getPoint());
        dist2 = outDir.lengthSquared();
        dist = Math.sqrt(dist2);
        outDir = outDir.multiplyByInverse((double)dist, epsilon);

        // pdf = 1 / A_pixel transformed to area measure

        cosA = thisNode.getNormal().dotProduct(outDir);

        // pdf = 1/APixel * (r^2 / cos(dir, eyeNormal) * (cos(dir, patchNormal) / d^2)
        //                 |__> to spherical.angle           |__> to area on patch

        // Three cosines : r^2 / cos = 1 / cos^3 since r is length
        // of viewing ray to the pixel.
        final double pixelArea = camera.getViewPlaneWidth() / camera.getViewportXSize() *
            (camera.getViewPlaneHeight() / camera.getViewportYSize());
        localPdf = 1.0 / (pixelArea * cosA * cosA * cosA);

        cosB = -newNode.getNormal().dotProduct(outDir);
        localPdf = PathVertex.areaDensity(localPdf, cosB, dist2);

        if ( pdf != null && pdf.length > 0 ) {
            pdf[0] = localPdf;
        }
        if ( pdfRR != null && pdfRR.length > 0 ) {
            pdfRR[0] = 1.0;
        }

        return localPdf;
    }
}
