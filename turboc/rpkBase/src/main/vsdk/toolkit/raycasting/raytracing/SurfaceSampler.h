#ifndef __SURFACE_SAMPLER__
#define __SURFACE_SAMPLER__

#include "vsdk/toolkit/raycasting/raytracing/Sampler.h"

/**
A surface sampler is for scattering on surfaces. Here we need
extra parameters to decide if russian roulette is necessary and
flags to indicate what components of the bsdf should be sampled
and evaluated.
*/
class SurfaceSampler : public Sampler {
  protected:
    bool m_computeFromNextPdf;
    bool m_computeBsdfComponents;

    static void DetermineRayType(SimpleRaytracingPathNode *thisNode, SimpleRaytracingPathNode *newNode, const Vector3Dd *dir);

  public:
    SurfaceSampler();

    /**
    DoBsdfEval : this just evaluates the bsdf but depending on
    m_computeBsdfComponents uses BsdfEval or BsdfEvalComponents
    Introduced to share code
    */
    ColorRgb
    DoBsdfEval(
        const PhongBidirScattDistFunc *bsdf,
        RpkRayHit *hit,
        const PhongBidirScattDistFunc *inBsdf,
        const PhongBidirScattDistFunc *outBsdf,
        const Vector3Dd *in,
        const Vector3Dd *out,
        char flags,
        BsdfComp *bsdfComp, double epsilon) const;

    // Sample : newNode gets filled, others may change
    //   Return true if the node was filled in, false if path Ends
    //   When path ends (absorption) the type of thisNode is adjusted to 'Ends'
    virtual bool
    sample(
        Camera *camera,
        const SceneQuery *sceneQuery,
        SceneQueryWorkspace *sceneSceneQueryWorkspace,
        Background *sceneBackground,
        SimpleRaytracingPathNode *prevNode,
        SimpleRaytracingPathNode *thisNode,
        SimpleRaytracingPathNode *newNode,
        double x1,
        double x2,
        double epsilon,
        bool doRR,
        char flags) = 0;

    // EvalPDF : returns probabilityDensityFunction INCLUDING russian roulette. Separate
    // components can be obtained through probabilityDensityFunction and probabilityDensityFunctionRR params
    virtual double
    evalPDF(
        Camera *camera,
        SimpleRaytracingPathNode *thisNode,
        SimpleRaytracingPathNode *newNode,
        double epsilon,
        char flags,
        double *probabilityDensityFunction = NULL,
        double *probabilityDensityFunctionRR = NULL) = 0;

    // Use this for calculating f.i. eyeEndNode->Previous pdf(Next).
    // The newNode is calculated, thisNode should be and end node connecting
    // to another sub path end node. prevNode is that other sub-path
    // endNode.
    virtual double
    EvalPDFPrev(
        SimpleRaytracingPathNode *prevNode,
        SimpleRaytracingPathNode *thisNode,
        SimpleRaytracingPathNode *newNode,
        char flags,
        double *probabilityDensityFunction,
        double *probabilityDensityFunctionRR,
        double epsilon) = 0;

    // bool computeFromNextPdf : if true the surface sampler will
    //   compute pdfFromNext in the prevNode. This is needed for
    //   bidirectional algorithm's
    void SetComputeFromNextPdf(bool computeFromNextPdf);

    void SetComputeBsdfComponents(bool computeBsdfComponents);
};

inline
SurfaceSampler::SurfaceSampler() {
    m_computeFromNextPdf = false;
    m_computeBsdfComponents = false;
}

inline ColorRgb
SurfaceSampler::DoBsdfEval(
        const PhongBidirScattDistFunc *bsdf,
        RpkRayHit *hit,
        const PhongBidirScattDistFunc *inBsdf,
        const PhongBidirScattDistFunc *outBsdf,
        const Vector3Dd *in,
        const Vector3Dd *out,
        char flags,
        BsdfComp *bsdfComp, double epsilon) const {
    if ( m_computeBsdfComponents ) {
        if ( bsdf == NULL ) {
            return ColorRgb(0.0, 0.0, 0.0);
        } else {
            return bsdf->bsdfEvalComponents(hit->shadingContext(NULL, epsilon), inBsdf, outBsdf, in, out, flags, *bsdfComp);
        }
    } else {
        bsdfComp->Clear();
        if ( bsdf == NULL ) {
            return ColorRgb(0.0, 0.0, 0.0);
        } else {
            return bsdf->evaluate(hit->shadingContext(NULL, epsilon), inBsdf, outBsdf, in, out, flags);
        }
    }
}

inline void
SurfaceSampler::SetComputeFromNextPdf(bool computeFromNextPdf) {
    m_computeFromNextPdf = computeFromNextPdf;
}

inline void
SurfaceSampler::SetComputeBsdfComponents(bool computeBsdfComponents) {
    m_computeBsdfComponents = computeBsdfComponents;
}

#endif
