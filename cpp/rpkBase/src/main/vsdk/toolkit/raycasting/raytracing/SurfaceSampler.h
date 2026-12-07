#ifndef __SURFACE_SAMPLER__
#define __SURFACE_SAMPLER__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/raycasting/raytracing/Sampler.h"
#include "vsdk/toolkit/environment/camera/CameraRaySampler.h"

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
        const PhongBidirectionalScatteringDistributionFunction *bsdf,
        RpkRayHit *hit,
        const PhongBidirectionalScatteringDistributionFunction *inBsdf,
        const PhongBidirectionalScatteringDistributionFunction *outBsdf,
        const Vector3Dd *in,
        const Vector3Dd *out,
        int flags,
        BsdfComp *bsdfComp,
        double epsilon) const;

    // Sample : newNode gets filled, others may change
    //   Return true if the node was filled in, false if path Ends
    //   When path ends (absorption) the type of thisNode is adjusted to 'Ends'
    virtual bool
    sample(
        const CameraRaySampler *camera,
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
        int flags) = 0;

    // EvalPDF : returns probabilityDensityFunction INCLUDING russian roulette. Separate
    // components can be obtained through probabilityDensityFunction and probabilityDensityFunctionRR params
    virtual double
    evalPDF(
        const CameraRaySampler *camera,
        SimpleRaytracingPathNode *thisNode,
        SimpleRaytracingPathNode *newNode,
        double epsilon,
        int flags,
        double *probabilityDensityFunction = nullptr,
        double *probabilityDensityFunctionRR = nullptr) = 0;

    // Use this for calculating f.i. eyeEndNode->Previous pdf(Next).
    // The newNode is calculated, thisNode should be and end node connecting
    // to another sub path end node. prevNode is that other sub-path
    // endNode.
    virtual double
    EvalPDFPrev(
        SimpleRaytracingPathNode *prevNode,
        SimpleRaytracingPathNode *thisNode,
        SimpleRaytracingPathNode *newNode,
        int flags,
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

inline void
SurfaceSampler::SetComputeFromNextPdf(bool computeFromNextPdf) {
    m_computeFromNextPdf = computeFromNextPdf;
}

inline void
SurfaceSampler::SetComputeBsdfComponents(bool computeBsdfComponents) {
    m_computeBsdfComponents = computeBsdfComponents;
}

#endif
