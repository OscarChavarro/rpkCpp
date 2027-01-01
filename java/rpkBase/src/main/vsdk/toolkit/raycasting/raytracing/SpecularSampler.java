/**
Path node sampler using PERFECT SPECULAR reflection/refraction only

BEWARE
This is a 'dirac' sampler, meaning that the pdf
for generating the outgoing direction is infinite (dirac)
You CANNOT use these samplers together with other samplers
for multiple importance sampling!

All probabilityDensityFunction evaluations should be multiplied by infinity.

I currently use it only in classical raytracing
*/

package vsdk.toolkit.raycasting.raytracing;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.material.ScatteringComponent;
import vsdk.toolkit.environment.material.ScatteringFrame;
import vsdk.toolkit.raycasting.common.SimpleRaytracingPathNode;
import vsdk.toolkit.render.sampling.PathRayType;
import vsdk.toolkit.scene.RpkBackground;
import vsdk.toolkit.environment.camera.CameraRaySampler;
import vsdk.toolkit.scene.SceneQuery;
import vsdk.toolkit.scene.SceneQueryWorkspace;

public class SpecularSampler extends SurfaceSampler {
    @Override
    public boolean sample(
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
        final Vector3Dd dir;
        double pdfDir = 1.0;
        final boolean reflect;

        // Choose a scattering mode : reflection vs. refraction
        ColorRgb reflectance = new ColorRgb(0.0, 0.0, 0.0);
        if ( thisNode.useBsdf != null ) {
            boolean[] shadingPointOk = {false};
            thisNode.hit.shadingPoint(shadingPointOk, epsilon); // Only whether the shading normal is known matters
            if ( !shadingPointOk[0] ) {
                return false;
            }
            reflectance = thisNode.useBsdf.scatteredPower(ScatteringComponent.reflectionComponents(flags), null);
        }
        ColorRgb transmittance = new ColorRgb(0.0, 0.0, 0.0);
        if ( thisNode.useBsdf != null ) {
            boolean[] shadingPointOk = {false};
            thisNode.hit.shadingPoint(shadingPointOk, epsilon); // Only whether the shading normal is known matters
            if ( !shadingPointOk[0] ) {
                return false;
            }
            transmittance = thisNode.useBsdf.scatteredPower(ScatteringComponent.transmissionComponents(flags), null);
        }

        double avgReflectance = reflectance.average();
        double avgTransmittance = transmittance.average();
        double avgScattering = avgReflectance + avgTransmittance;

        if ( avgScattering < epsilon ) {
            return false;
        }

        // Just using one of the random numbers for scatter mode choice
        if ( x1 * avgScattering < avgReflectance ) {
            // REFLECT
            reflect = true;
            pdfDir *= avgReflectance / avgScattering;

            dir = ScatteringFrame.idealReflection(thisNode.getInDirT(), thisNode.getNormal());
        } else {
            // REFRACT
            boolean[] dummyBoolean = {false};

            reflect = false;
            pdfDir *= avgTransmittance / avgScattering;

            // A null medium is vacuum
            final double inIndex = thisNode.inBsdf == null ? 1.0 : thisNode.inBsdf.getRefractionIndex();
            final double outIndex = thisNode.outBsdf == null ? 1.0 : thisNode.outBsdf.getRefractionIndex();

            dir = ScatteringFrame.idealRefraction(
                thisNode.getInDirT(),
                thisNode.getNormal(),
                inIndex,
                outIndex,
                dummyBoolean);
        }

        if ( pdfDir < epsilon ) {
            return false;
        }

        // Reflection Type, changes thisNode->rayType and newNode->inBsdf
        DetermineRayType(thisNode, newNode, dir);

        // Transfer
        if ( !sampleTransfer(
                sceneQuery,
                sceneSceneQueryWorkspace,
                sceneBackground,
                thisNode,
                newNode,
                dir,
                pdfDir,
                epsilon) ) {
            thisNode.setRayType(PathRayType.STOPS);
            return false;
        }

        // Fill in bsdf evaluation. This is just reflectance or transmittance
        // No components yet here !!
        if ( reflect ) {
            thisNode.setBsdfEval(reflectance);
        } else {
            thisNode.setBsdfEval(transmittance);
        }

        // Fill in probability for previous node, normally not yet used
        if ( computeFromNextPdf && prevNode != null ) {
            double cosI = thisNode.getNormal().dotProduct(thisNode.getInDirF());
            double pdfDirI;
            double pdfRR;

            // prevPdf : new->this->prev pdf evaluation
            // normal direction is handled by the evalPdf routine

            pdfRR = avgScattering;
            pdfDirI = pdfDir;

            prevNode.setRrPdfFromNext(pdfRR);
            prevNode.setPdfFromNext(thisNode.previousAreaDensity(pdfDirI, cosI));
        }

        return true; // Node filled in
    }

    @Override
    public double evalPDF(
        CameraRaySampler camera,
        SimpleRaytracingPathNode thisNode,
        SimpleRaytracingPathNode newNode,
        double epsilon,
        int flags,
        double[] probabilityDensityFunction,
        double[] probabilityDensityFunctionRR)
    {
        if ( probabilityDensityFunction != null && probabilityDensityFunction.length > 0 ) {
            probabilityDensityFunction[0] = 0.0;
        }
        if ( probabilityDensityFunctionRR != null && probabilityDensityFunctionRR.length > 0 ) {
            probabilityDensityFunctionRR[0] = 0.0;
        }
        return 0.0;
    }

    @Override
    public double EvalPDFPrev(
        SimpleRaytracingPathNode prevNode,
        SimpleRaytracingPathNode thisNode,
        SimpleRaytracingPathNode newNode,
        int flags,
        double[] probabilityDensityFunction,
        double[] probabilityDensityFunctionRR,
        double epsilon)
    {
        if ( probabilityDensityFunction != null && probabilityDensityFunction.length > 0 ) {
            probabilityDensityFunction[0] = 0.0;
        }
        if ( probabilityDensityFunctionRR != null && probabilityDensityFunctionRR.length > 0 ) {
            probabilityDensityFunctionRR[0] = 0.0;
        }
        return 0.0;
    }
}
