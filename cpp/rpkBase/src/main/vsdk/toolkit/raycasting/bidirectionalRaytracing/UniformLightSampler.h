#ifndef __UNIFORM_LIGHT_SAMPLER__
#define __UNIFORM_LIGHT_SAMPLER__

#ifdef RAYTRACING_ENABLED

#include "vsdk/toolkit/raycasting/bidirectionalRaytracing/LightList.h"
#include "vsdk/toolkit/raycasting/raytracing/Sampler.h"
#include "vsdk/toolkit/environment/camera/CameraRaySampler.h"

class UniformLightSampler final : public NextEventSampler {
  private:
    LightList *lightList;
    LightListIterator *iterator;
    Patch *currentPatch;
    bool unitsActive;

  public:
    explicit UniformLightSampler(LightList *inLightList);
    ~UniformLightSampler() final;

    bool ActivateFirstUnit() final;

    bool ActivateNextUnit() final;

    // Sample : newNode gets filled, others may change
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
        bool doRR,
        int flags) final;

    double
    evalPDF(
        const CameraRaySampler *camera,
        SimpleRaytracingPathNode *thisNode,
        SimpleRaytracingPathNode *newNode,
        double epsilon,
        int flags,
        double *pdf,
        double *pdfRR) final;
};

#endif

#endif
