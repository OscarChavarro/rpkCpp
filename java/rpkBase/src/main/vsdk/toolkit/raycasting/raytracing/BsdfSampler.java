/**
Path node sampler using bsdf sampling
*/

package vsdk.toolkit.raycasting.raytracing;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.material.SurfaceShadingPoint;
import vsdk.toolkit.render.sampling.PathRayType;
import vsdk.toolkit.render.sampling.PathVertex;
import vsdk.toolkit.raycasting.common.SimpleRaytracingPathNode;
import vsdk.toolkit.scene.RpkBackground;
import vsdk.toolkit.environment.camera.CameraRaySampler;
import vsdk.toolkit.scene.SceneQuery;
import vsdk.toolkit.scene.SceneQueryWorkspace;

public class BsdfSampler extends SurfaceSampler {
    // Sample : newNode gets filled, others may change
    //   Return true if the node was filled in, false if path ends.
    //   If path ends (absorption) the type of thisNode is adjusted to 'Ends'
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
        double[] pdfDir = new double[] {0.0};

        // Sample direction
        Vector3Dd dir = new Vector3Dd(0.0, 0.0, 0.0);

        boolean[] shadingPointOk = {false};
        SurfaceShadingPoint thisShadingPoint = thisNode.hit.shadingPoint(shadingPointOk, epsilon);
        if ( thisNode.useBsdf != null && shadingPointOk[0] ) {
            dir = thisNode.useBsdf.scatteringSample(
                thisShadingPoint,
                thisNode.inBsdf,
                thisNode.outBsdf,
                thisNode.getInDirF(),
                doRR,
                flags,
                x1,
                x2,
                pdfDir);
        }

        if ( pdfDir[0] <= epsilon ) {
            // No good sample
            return false;
        }

        newNode.setAccumulatedRussianRouletteFactors(thisNode.getAccumulatedRussianRouletteFactors());
        if ( doRR ) {
            ColorRgb albedo = new ColorRgb();
            albedo = new ColorRgb(0.0, 0.0, 0.0);
            if ( thisNode.useBsdf != null && shadingPointOk[0] ) {
                albedo = new ColorRgb(thisNode.useBsdf.scatteredPower(flags, null));
            }
            newNode.setAccumulatedRussianRouletteFactors(newNode.getAccumulatedRussianRouletteFactors() * albedo.average());
        }

        // Reflection Type, changes thisNode->rayType and newNode->inBsdf
        DetermineRayType(thisNode, newNode, dir);

        // Transfer
        if ( !sampleTransfer(sceneQuery, sceneSceneQueryWorkspace, sceneBackground, thisNode, newNode, dir, pdfDir[0], epsilon) ) {
            thisNode.setRayType(PathRayType.STOPS);
            return false;
        }

        // Fill in bsdf of current node
        thisNode.setBsdfEval(DoBsdfEval(
            thisNode.useBsdf,
            thisNode.hit,
            thisNode.inBsdf,
            thisNode.outBsdf,
            thisNode.getInDirF(),
            newNode.getInDirT(),
            flags,
            thisNode.bsdfComp, epsilon));

        // Accumulate scattering components
        thisNode.setUsedComponents(flags);
        newNode.setAccUsedComponents((thisNode.getAccUsedComponents() | thisNode.getUsedComponents()));

        // Fill in probability for previous node
        if ( computeFromNextPdf && prevNode != null ) {
            double cosI = thisNode.getNormal().dotProduct(thisNode.getInDirF());
            double[] pdfDirI = new double[] {0.0};
            double[] pdfRR = new double[] {0.0};

            if ( thisNode.useBsdf != null && shadingPointOk[0] ) {
                // prevpdf : new->this->prev pdf evaluation
                // normal direction is handled by the evalpdf routine
                // Are the flags usable in both directions?
                thisNode.useBsdf.scatteringDensity(thisShadingPoint, thisNode.outBsdf, thisNode.inBsdf, newNode.getInDirT(), thisNode.getInDirF(), flags, pdfDirI, pdfRR);
            }

            prevNode.setRrPdfFromNext(pdfRR[0]);
            prevNode.setPdfFromNext(thisNode.previousAreaDensity(pdfDirI[0], cosI));
        }

        return true; // Node filled in
    }

    // Use this for N.E.E. : connecting a light node with an eye node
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
        double[] pdfH = new double[1];
        double[] pdfRRH = new double[1];

        if ( pdf == null ) {
            pdf = pdfH;
        }
        if ( pdfRR == null ) {
            pdfRR = pdfRRH;
        }

        // More efficient with extra params?
        double dist2;
        double dist;
        Vector3Dd outDir = new Vector3Dd();

        outDir = newNode.hit.getPoint().subtract(thisNode.hit.getPoint());
        dist2 = outDir.lengthSquared();
        dist = Math.sqrt(dist2);
        outDir = outDir.multiplyByInverse((double)dist, epsilon);

        // Beware : NOT RECIPROKE!
        double[] pdfDir = new double[] {0.0};
        pdfRR[0] = 0.0;
        boolean[] shadingPointOk = {false};
        SurfaceShadingPoint thisShadingPoint = thisNode.hit.shadingPoint(shadingPointOk, epsilon);
        if ( thisNode.useBsdf != null && shadingPointOk[0] ) {
            thisNode.useBsdf.scatteringDensity(thisShadingPoint, thisNode.inBsdf, thisNode.outBsdf, thisNode.getInDirF(), outDir, flags, pdfDir, pdfRR);
        }

        // To area measure
        double cosA;

        cosA = -outDir.dotProduct(newNode.getNormal());

        pdf[0] = PathVertex.areaDensity(pdfDir[0], cosA, dist2);

        return pdf[0] * pdfRR[0];
    }

    // Use this for calculating f.i. eyeEndNode->Previous pdf(Next).
    // The newNode is calculated, thisNode should be and end node connecting
    // to another sub path end node. prevNode is that other subpath
    // endNode.
    @Override
    public double
    EvalPDFPrev(
        SimpleRaytracingPathNode prevNode,
        SimpleRaytracingPathNode thisNode,
        SimpleRaytracingPathNode newNode,
        int flags,
        double[] pdf,
        double[] pdfRR,
        double epsilon)
    {
        double[] pdfH = new double[1];
        double[] pdfRRH = new double[1];
        Vector3Dd outDir = new Vector3Dd();

        if ( pdf == null ) {
            pdf = pdfH;
        }
        if ( pdfRR == null ) {
            pdfRR = pdfRRH;
        }

        // More efficient with extra params?
        outDir = prevNode.hit.getPoint().subtract(thisNode.hit.getPoint());
        outDir = outDir.normalized(epsilon);

        // Beware : NOT RECIPROCAL!
        double[] pdfDir = new double[] {0.0};
        pdfRR[0] = 0.0;
        boolean[] shadingPointOk = {false};
        SurfaceShadingPoint thisShadingPoint = thisNode.hit.shadingPoint(shadingPointOk, epsilon);
        if ( thisNode.useBsdf != null && shadingPointOk[0] ) {
            thisNode.useBsdf.scatteringDensity(thisShadingPoint, thisNode.outBsdf, thisNode.inBsdf, outDir, thisNode.getInDirF(), flags, pdfDir, pdfRR);
        }

        // To area measure
        double cosB = thisNode.getInDirF().dotProduct(thisNode.getNormal());

        pdf[0] = thisNode.previousAreaDensity(pdfDir[0], cosB);

        return pdf[0] * pdfRR[0];
    }
}
