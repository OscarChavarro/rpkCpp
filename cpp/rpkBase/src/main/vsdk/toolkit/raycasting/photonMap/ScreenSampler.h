/**
Samples a random point on the view screen and traces the viewing ray.
*/

#ifndef __SCREEN_SAMPLER__
#define __SCREEN_SAMPLER__

#include "vsdk/toolkit/material/RendererConfiguration.h"

#ifdef RAYTRACING_ENABLED

#include "vsdk/toolkit/scene/Camera.h"
#include "vsdk/toolkit/raycasting/raytracing/Sampler.h"

class ScreenSampler final : public Sampler {
  public:
    bool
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
        bool doRR = false,
        char flags = BsdfComponentInfo::BSDF_ALL_COMPONENTS) final;

    double
    evalPDF(
        Camera *camera,
        SimpleRaytracingPathNode *thisNode,
        SimpleRaytracingPathNode *newNode,
        double epsilon,
        char flags = BsdfComponentInfo::BSDF_ALL_COMPONENTS,
        double *probabilityDensityFunction = nullptr,
        double *probabilityDensityFunctionRR = nullptr) final;
};

#endif

#endif
