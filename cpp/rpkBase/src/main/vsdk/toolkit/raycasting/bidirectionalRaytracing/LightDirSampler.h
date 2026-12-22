/**
Samples a direction from a light source point.
It's kind of a dual of a pixel sampler.
*/

#ifndef __LIGHT_DIR_SAMPLER__
#define __LIGHT_DIR_SAMPLER__

#include "vsdk/toolkit/environment/material/ScatteringComponent.h"

#ifdef RAYTRACING_ENABLED

#include "vsdk/toolkit/raycasting/raytracing/Sampler.h"
#include "vsdk/toolkit/environment/camera/CameraRaySampler.h"

class LightDirSampler final : public Sampler {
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
