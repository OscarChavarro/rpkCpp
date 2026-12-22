/**
Generic class for samplers. Samplers operate on
path nodes and have to possible actions :
  - sample : fill in a new path node and evaluate bsdf's and pdf's
             where necessary.
  - connect : connect to sub-paths and evaluate the necessary
              bsdf's and pdf's.
*/

#ifndef __SAMPLER__
#define __SAMPLER__

#include "vsdk/toolkit/environment/material/ScatteringComponent.h"

#ifdef RAYTRACING_ENABLED
#include "vsdk/toolkit/environment/material/PhongMaterial.h"
#include "vsdk/toolkit/raycasting/common/SimpleRaytracingPathNode.h"
#include "vsdk/toolkit/scene/RpkBackground.h"
#include "vsdk/toolkit/scene/SceneQuery.h"
#include "vsdk/toolkit/environment/camera/CameraRaySampler.h"

class Sampler {
  protected:
    virtual bool sampleTransfer(
        const SceneQuery *sceneQuery,
        SceneQueryWorkspace *sceneSceneQueryWorkspace,
        RpkBackground *sceneBackground,
        SimpleRaytracingPathNode *thisNode,
        SimpleRaytracingPathNode *newNode,
        Vector3Dd *dir,
        double pdfDir,
        double epsilon);

  public:
    // Sample : newNode gets filled, others may change
    //   Return true if the node was filled in, false if path Ends
    //   When path ends (absorption) the type of thisNode is adjusted to 'Ends'
    Sampler();
    virtual ~Sampler();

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
        bool doRR = false,
        int flags = ScatteringComponent::SCATTERING_ALL) = 0;

    virtual double
    evalPDF(
        const CameraRaySampler *camera,
        SimpleRaytracingPathNode *thisNode,
        SimpleRaytracingPathNode *newNode,
        double epsilon,
        int flags = ScatteringComponent::SCATTERING_ALL,
        double *probabilityDensityFunction = nullptr,
        double *probabilityDensityFunctionRR = nullptr) = 0;
};

inline Sampler::Sampler() {
}

inline Sampler::~Sampler() {
}

#include "vsdk/toolkit/raycasting/raytracing/NextEventSampler.h"
#include "vsdk/toolkit/raycasting/raytracing/SurfaceSampler.h"

#endif

#endif
