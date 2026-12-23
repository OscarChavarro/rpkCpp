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
    bool computeFromNextPdf;
    bool computeBsdfComponents;

    static void DetermineRayType(SimpleRaytracingPathNode *thisNode, SimpleRaytracingPathNode *newNode, const Vector3Dd *dir);

  public:
    SurfaceSampler();

    /**
    DoBsdfEval : this just evaluates the bsdf but depending on
    computeBsdfComponents uses BsdfEval or BsdfEvalComponents
    Introduced to share code
    */
    ColorRgb
    DoBsdfEval(
        const PhongMaterial *bsdf,
        RpkRayHit *hit,
        const PhongMaterial *inBsdf,
        const PhongMaterial *outBsdf,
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
        RpkBackground *sceneBackground,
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

    // bool inComputeFromNextPdf : if true the surface sampler will
    //   compute pdfFromNext in the prevNode. This is needed for
    //   bidirectional algorithm's
    void SetComputeFromNextPdf(bool inComputeFromNextPdf);

    void SetComputeBsdfComponents(bool inComputeBsdfComponents);
};

inline
SurfaceSampler::SurfaceSampler() {
    computeFromNextPdf = false;
    computeBsdfComponents = false;
}

inline void
SurfaceSampler::SetComputeFromNextPdf(bool inComputeFromNextPdf) {
    computeFromNextPdf = inComputeFromNextPdf;
}

inline void
SurfaceSampler::SetComputeBsdfComponents(bool inComputeBsdfComponents) {
    computeBsdfComponents = inComputeBsdfComponents;
}

#endif
