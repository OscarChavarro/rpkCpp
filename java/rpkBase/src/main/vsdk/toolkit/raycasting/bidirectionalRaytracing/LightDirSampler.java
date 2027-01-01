/**
Samples a direction from a light source point.
It's kind of a dual of a pixel sampler.
*/

package vsdk.toolkit.raycasting.bidirectionalRaytracing;

import vsdk.toolkit.common.color.ColorRgb;

import vsdk.toolkit.common.logging.Logger;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.material.ScatteringComponent;
import vsdk.toolkit.environment.material.SurfaceShadingPoint;
import vsdk.toolkit.render.sampling.PathRayType;
import vsdk.toolkit.render.sampling.PathVertex;
import vsdk.toolkit.raycasting.common.SimpleRaytracingPathNode;
import vsdk.toolkit.raycasting.raytracing.Sampler;
import vsdk.toolkit.scene.RpkBackground;
import vsdk.toolkit.environment.camera.CameraRaySampler;
import vsdk.toolkit.scene.SceneQuery;
import vsdk.toolkit.scene.SceneQueryWorkspace;

public class LightDirSampler extends Sampler {
    /**
    sample : newNode gets filled, others may change
    */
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
        double[] pdfDir = new double[] {0.0};

        if ( thisNode.hit.getMaterial() == null || !thisNode.hit.getMaterial().hasEmission() ) {
            Logger.reportMessage(this, Logger.ERROR, "CLightDirSampler::sample", "No EDF");
            return false;
        }

        // Sample a light direction
        Vector3Dd dir = new Vector3Dd(0.0, 0.0, 0.0);
        if ( thisNode.hit.getMaterial() != null && thisNode.hit.getMaterial().hasEmission() ) {
            boolean[] shadingPointOk = {false};
            SurfaceShadingPoint lightShadingPoint = thisNode.hit.shadingPoint(shadingPointOk, epsilon);
            if ( !shadingPointOk[0] ) {
                return false;
            }
            final ColorRgb[] emittedRadiance = new ColorRgb[] {new ColorRgb(0.0, 0.0, 0.0)};
            dir = thisNode.hit.getMaterial().emissionSample(lightShadingPoint, ScatteringComponent.DIFFUSE, x1, x2, emittedRadiance, pdfDir);
            thisNode.setBsdfEval(emittedRadiance[0]);
        }

        if ( pdfDir[0] < epsilon ) {
            return false;
        } // Zero probabilityDensityFunction event, no valid sample

        // Determine ray type
        thisNode.setRayType(PathRayType.STARTS);
        newNode.inBsdf = thisNode.outBsdf; // Light can be placed in a medium

        // Transfer
        if ( !sampleTransfer(sceneQuery, sceneSceneQueryWorkspace, sceneBackground, thisNode, newNode, dir, pdfDir[0], epsilon) ) {
            thisNode.setRayType(PathRayType.STOPS);
            return false;
        }

        // Diffuse lights only, put this correctly in 'bsdfEval'
        thisNode.bsdfComp.Clear();
        thisNode.bsdfComp.Fill(thisNode.getBsdfEval(), ScatteringComponent.REFLECTION_DIFFUSE);

        // Component propagation
        thisNode.setUsedComponents(0); // the light...
        newNode.setAccUsedComponents((thisNode.getAccUsedComponents() | thisNode.getUsedComponents()));

        newNode.setAccumulatedRussianRouletteFactors(thisNode.getAccumulatedRussianRouletteFactors());

        return true;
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
        double pdfDir;
        double cosA;
        double dist;
        double dist2;
        Vector3Dd outDir = new Vector3Dd();

        if ( thisNode.hit.getMaterial() == null || !thisNode.hit.getMaterial().hasEmission() ) {
            Logger.reportMessage(this, Logger.ERROR, "CLightDirSampler::evalPdf", "No EDF");
            return 0.0;
        }
        // More efficient with extra params?

        outDir = newNode.hit.getPoint().subtract(thisNode.hit.getPoint());
        dist2 = outDir.lengthSquared();
        dist = Math.sqrt(dist2);
        outDir = outDir.multiplyByInverse((double)dist, epsilon);

        // EDF sampling
        if ( thisNode.hit.getMaterial() == null || !thisNode.hit.getMaterial().hasEmission() ) {
            pdfDir = 0.0;
        } else {
            boolean[] shadingPointOk = {false};
            SurfaceShadingPoint lightShadingPoint = thisNode.hit.shadingPoint(shadingPointOk, epsilon);
            if ( !shadingPointOk[0] ) {
                return 0.0;
            }
            double[] outPdf = new double[] {0.0};
            thisNode.hit.getMaterial().emissionEvaluate(lightShadingPoint, outDir, ScatteringComponent.DIFFUSE, outPdf);
            pdfDir = outPdf[0];
        }

        if ( pdfDir < 0.0 ) {
            // Back face of a light does not radiate !
            return 0.0;
        }

        cosA = -outDir.dotProduct(newNode.getNormal());

        double pdf = PathVertex.areaDensity(pdfDir, cosA, dist2);
        if ( probabilityDensityFunction != null && probabilityDensityFunction.length > 0 ) {
            probabilityDensityFunction[0] = pdf;
        }
        if ( probabilityDensityFunctionRR != null && probabilityDensityFunctionRR.length > 0 ) {
            probabilityDensityFunctionRR[0] = 1.0;
        }

        return pdf;
    }
}
