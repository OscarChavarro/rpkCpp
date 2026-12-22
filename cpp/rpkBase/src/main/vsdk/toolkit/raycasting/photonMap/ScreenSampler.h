/**
Samples a random point on the view screen and traces the viewing ray.
*/

#ifndef __SCREEN_SAMPLER__
#define __SCREEN_SAMPLER__

#include "vsdk/toolkit/environment/material/ScatteringComponent.h"

#ifdef RAYTRACING_ENABLED

#include "vsdk/toolkit/environment/camera/CameraRaySampler.h"
#include "vsdk/toolkit/raycasting/raytracing/Sampler.h"

class ScreenSampler final : public Sampler {
  public:
    bool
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
        int flags = ScatteringComponent::SCATTERING_ALL) final;

    double
    evalPDF(
        const CameraRaySampler *camera,
        SimpleRaytracingPathNode *thisNode,
        SimpleRaytracingPathNode *newNode,
        double epsilon,
        int flags = ScatteringComponent::SCATTERING_ALL,
        double *probabilityDensityFunction = nullptr,
        double *probabilityDensityFunctionRR = nullptr) final;
};

#endif

#endif
