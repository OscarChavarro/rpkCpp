package vsdk.toolkit.raycasting.raytracing;

import vsdk.toolkit.common.color.ColorRgb;

import vsdk.toolkit.common.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.material.ScatteringComponent;
import vsdk.toolkit.raycasting.common.PathRayType;
import vsdk.toolkit.raycasting.common.SimpleRaytracingPathNode;
import vsdk.toolkit.scene.RpkBackground;
import vsdk.toolkit.environment.camera.CameraRaySampler;
import vsdk.toolkit.scene.SceneQuery;
import vsdk.toolkit.scene.SceneQueryWorkspace;

public class PixelSampler extends Sampler {
    private double m_px; // Viewport position of the upper left corner of the pixel
    private double m_py;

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
        dir = camera.generateDirection(m_px + x1, m_py + x2);
        double distPixel2 = dir.lengthSquared();
        double distPixel = Math.sqrt(distPixel2);
        dir = dir.multiplyByInverse((double)distPixel, epsilon);

        double cosPixel = Math.abs(camera.getFront().dotProduct(dir));

        final double pixelArea = camera.getViewPlaneWidth() / camera.getViewportXSize() *
            (camera.getViewPlaneHeight() / camera.getViewportYSize());
        double pdfDir = ((1.0 / pixelArea) * // 1 / Area pixel
                         (distPixel2 / cosPixel));  // Spherical angle measure

        // Determine ray type
        thisNode.m_rayType = PathRayType.STARTS;
        newNode.m_inBsdf = thisNode.m_outBsdf; // The camera can be placed in a medium

        // Transfer
        if ( !sampleTransfer(sceneQuery, sceneSceneQueryWorkspace, sceneBackground, thisNode, newNode, dir, pdfDir, epsilon) ) {
            thisNode.m_rayType = PathRayType.STOPS;
            return false;
        }

        // "Bsdf" in thisNode

        // Potential is one for all directions through a pixel
        thisNode.m_bsdfEval = new ColorRgb(1.0, 1.0, 1.0);

        // Make sure evaluation of eye components always includes the diff ref.
        thisNode.m_bsdfComp.Clear();
        thisNode.m_bsdfComp.Fill(thisNode.m_bsdfEval, ScatteringComponent.REFLECTION_DIFFUSE);

        // Component propagation
        thisNode.m_usedComponents = 0; // the eye...
        newNode.m_accUsedComponents = (thisNode.m_accUsedComponents | thisNode.m_usedComponents);

        newNode.accumulatedRussianRouletteFactors = thisNode.accumulatedRussianRouletteFactors; // No russian roulette

        return true;
    }

    // Set pixel : sets the current pixel. This pixel will be sampled
    public void SetPixel(CameraRaySampler defaultCamera, int nx, int ny, CameraRaySampler camera) {
        if ( camera == null ) {
            // Primary camera
            camera = defaultCamera;
        }

        m_px = (double)nx;
        m_py = (double)ny;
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
        outDir = newNode.m_hit.getPoint().subtract(thisNode.m_hit.getPoint());
        dist2 = outDir.lengthSquared();
        dist = Math.sqrt(dist2);
        outDir = outDir.multiplyByInverse((double)dist, epsilon);

        // pdf = 1 / A_pixel transformed to area measure

        cosA = thisNode.m_normal.dotProduct(outDir);

        // pdf = 1/APixel * (r^2 / cos(dir, eyeNormal) * (cos(dir, patchNormal) / d^2)
        //                 |__> to spherical.angle           |__> to area on patch

        // Three cosines : r^2 / cos = 1 / cos^3 since r is length
        // of viewing ray to the pixel.
        final double pixelArea = camera.getViewPlaneWidth() / camera.getViewportXSize() *
            (camera.getViewPlaneHeight() / camera.getViewportYSize());
        localPdf = 1.0 / (pixelArea * cosA * cosA * cosA);

        cosB = -newNode.m_normal.dotProduct(outDir);
        localPdf = localPdf * cosB / dist2;

        if ( pdf != null && pdf.length > 0 ) {
            pdf[0] = localPdf;
        }
        if ( pdfRR != null && pdfRR.length > 0 ) {
            pdfRR[0] = 1.0;
        }

        return localPdf;
    }
}
