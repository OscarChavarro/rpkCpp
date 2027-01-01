package vsdk.toolkit.raycasting.raytracing;

import vsdk.toolkit.environment.material.PhongMaterial;
import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.material.SurfaceShadingPoint;
import vsdk.toolkit.environment.material.ScatteringComponent;
import vsdk.toolkit.environment.geometry.elements.RayHitFlag;
import vsdk.toolkit.render.sampling.PathRayType;
import vsdk.toolkit.raycasting.common.BsdfComp;
import vsdk.toolkit.raycasting.common.SimpleRaytracingPathNode;
import vsdk.toolkit.scene.RpkBackground;
import vsdk.toolkit.environment.camera.CameraRaySampler;
import vsdk.toolkit.scene.SceneQuery;
import vsdk.toolkit.scene.SceneQueryWorkspace;
import vsdk.toolkit.environment.geometry.elements.RpkRayHit;

/**
A surface sampler is for scattering on surfaces. Here we need
extra parameters to decide if russian roulette is necessary and
flags to indicate what components of the bsdf should be sampled
and evaluated.
*/
public abstract class SurfaceSampler extends Sampler {
    protected boolean computeFromNextPdf;
    protected boolean computeBsdfComponents;

    public SurfaceSampler() {
        computeFromNextPdf = false;
        computeBsdfComponents = false;
    }

    protected static void DetermineRayType(SimpleRaytracingPathNode thisNode, SimpleRaytracingPathNode newNode, Vector3Dd dir) {
        double cosThisPatch = dir.dotProduct(thisNode.getNormal());

        if ( cosThisPatch < 0 ) {
            // Refraction !
            if ( (thisNode.hit.getFlags() & RayHitFlag.BACK) != 0 ) {
                thisNode.setRayType(PathRayType.LEAVES);
            } else {
                thisNode.setRayType(PathRayType.ENTERS);
            }

            newNode.inBsdf = thisNode.outBsdf;
        } else {
            // Reflection
            thisNode.setRayType(PathRayType.REFLECTS);
            newNode.inBsdf = thisNode.inBsdf; // staying in same medium
        }
    }

    /**
    DoBsdfEval : this just evaluates the bsdf but depending on
    computeBsdfComponents uses BsdfEval or BsdfEvalComponents
    Introduced to share code
    */
    public ColorRgb
    DoBsdfEval(
        PhongMaterial bsdf,
        RpkRayHit hit,
        PhongMaterial inBsdf,
        PhongMaterial outBsdf,
        Vector3Dd in,
        Vector3Dd out,
        int flags,
        BsdfComp bsdfComp,
        double epsilon)
    {
        boolean[] ok = {false};
        final SurfaceShadingPoint context = hit.shadingPoint(ok, epsilon);

        if ( bsdfComp != null ) {
            bsdfComp.Clear();
        }
        if ( bsdf == null ) {
            return new ColorRgb(0.0, 0.0, 0.0);
        }

        if ( computeBsdfComponents ) {
            ColorRgb[] componentArray = new ColorRgb[ScatteringComponent.SCATTERING_COMPONENTS];
            for ( int i = 0; i < ScatteringComponent.SCATTERING_COMPONENTS; i++ ) {
                componentArray[i] = new ColorRgb(0.0, 0.0, 0.0);
            }
            final ColorRgb radiance = bsdf.scatteringEvaluateComponents(context, inBsdf, outBsdf, in, out, flags, componentArray);
            if ( bsdfComp != null ) {
                for ( int i = 0; i < ScatteringComponent.SCATTERING_COMPONENTS; i++ ) {
                    bsdfComp.asArray()[i] = componentArray[i];
                }
            }
            return radiance;
        }

        return bsdf.scatteringEvaluate(context, inBsdf, outBsdf, in, out, flags);
    }

    // Sample : newNode gets filled, others may change
    //   Return true if the node was filled in, false if path Ends
    //   When path ends (absorption) the type of thisNode is adjusted to 'Ends'
    public abstract boolean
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
        int flags);

    // EvalPDF : returns probabilityDensityFunction INCLUDING russian roulette. Separate
    // components can be obtained through probabilityDensityFunction and probabilityDensityFunctionRR params
    public abstract double
    evalPDF(
        CameraRaySampler camera,
        SimpleRaytracingPathNode thisNode,
        SimpleRaytracingPathNode newNode,
        double epsilon,
        int flags,
        double[] probabilityDensityFunction,
        double[] probabilityDensityFunctionRR);

    // Use this for calculating f.i. eyeEndNode->Previous pdf(Next).
    // The newNode is calculated, thisNode should be and end node connecting
    // to another sub path end node. prevNode is that other sub-path
    // endNode.
    public abstract double
    EvalPDFPrev(
        SimpleRaytracingPathNode prevNode,
        SimpleRaytracingPathNode thisNode,
        SimpleRaytracingPathNode newNode,
        int flags,
        double[] probabilityDensityFunction,
        double[] probabilityDensityFunctionRR,
        double epsilon);

    // bool computeFromNextPdf : if true the surface sampler will
    //   compute pdfFromNext in the prevNode. This is needed for
    //   bidirectional algorithm's
    public void SetComputeFromNextPdf(boolean inComputeFromNextPdf) {
        computeFromNextPdf = inComputeFromNextPdf;
    }

    public void SetComputeBsdfComponents(boolean inComputeBsdfComponents) {
        computeBsdfComponents = inComputeBsdfComponents;
    }
}
