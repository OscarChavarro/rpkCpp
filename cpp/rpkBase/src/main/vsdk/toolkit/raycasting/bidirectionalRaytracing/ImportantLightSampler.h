#ifndef __IMPORTANT_LIGHT_SAMPLER__
#define __IMPORTANT_LIGHT_SAMPLER__

#include "vsdk/toolkit/material/RendererConfiguration.h"

#ifdef RAYTRACING_ENABLED

#include "vsdk/toolkit/raycasting/bidirectionalRaytracing/LightList.h"
#include "vsdk/toolkit/raycasting/raytracing/Sampler.h"

class ImportantLightSampler final : public NextEventSampler {
  private:
    LightList *lightList;

  public:
    explicit ImportantLightSampler(LightList *inLightList);

    // Sample : newNode gets filled, others may change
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
        bool doRR,
        char flags) final;

    double
    evalPDF(
        Camera *camera,
        SimpleRaytracingPathNode *thisNode,
        SimpleRaytracingPathNode *newNode,
        double epsilon,
        char flags,
        double *pdf,
        double *pdfRR) final;
};

#endif

#endif
