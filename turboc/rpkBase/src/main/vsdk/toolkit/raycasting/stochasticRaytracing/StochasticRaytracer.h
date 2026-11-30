#ifndef CONSTEXPR
#define CONSTEXPR const
#endif

#ifndef __STOCHASTIC_RAYTRACER__
#define __STOCHASTIC_RAYTRACER__

#include "vsdk/toolkit/material/RendererConfiguration.h"

#ifdef RAYTRACING_ENABLED

#include "vsdk/toolkit/raycasting/bidirectionalRaytracing/LightList.h"
#include "vsdk/toolkit/raycasting/common/RayTracer.h"
#include "vsdk/toolkit/raycasting/stochasticRaytracing/StochasticRaytracingConfiguration.h"

class StochasticRaytracerCallbackData;

class StochasticRaytracer: public RayTracer{ private:
    #define PHOTON_MAP_MIN_DIST ((double)0.02)
    #define PHOTON_MAP_MIN_DIST2 PHOTON_MAP_MIN_DIST * PHOTON_MAP_MIN_DIST
    static char name[];
    LightList *&lightList;
    StochasticRayTracingState &rayTracingState;

  public:
    static ColorRgb
    calcPixel( Camera *camera, const SceneQuery *sceneQuery, SceneQueryWorkspace *sceneSceneQueryWorkspace, Background *sceneBackground, int nx, int ny, StochasticRaytracerCallbackData *data);
  private:
    static ColorRgb stchsRaytrcGetScttrRadn( Camera *camera, const SceneQuery *sceneQuery, SceneQueryWorkspace *sceneSceneQueryWorkspace, Background *sceneBackground, SimpleRaytracingPathNode *thisNode, StochRaytrConfig *config, StorageReadout readout, RadianceMethod *radianceMethod, RenderOptions *renderOptions, double epsilon);
    static ColorRgb srGetDirectRadiance( Camera *camera, const SceneQuery *sceneQuery, SceneQueryWorkspace *sceneSceneQueryWorkspace, Background *sceneBackground, SimpleRaytracingPathNode *prevNode, StochRaytrConfig *config, StorageReadout readout, double epsilon);
    static ColorRgb stochasticRaytracerGetRadiance( Camera *camera, const SceneQuery *sceneQuery, SceneQueryWorkspace *sceneSceneQueryWorkspace, Background *sceneBackground, SimpleRaytracingPathNode *thisNode, StochRaytrConfig *config, StorageReadout readout, int usedScatterSamples, RadianceMethod *radianceMethod, RenderOptions *renderOptions, double epsilon);

  public:
    StochasticRaytracer( LightList *&inLightList, StochasticRayTracingState &inRayTracingState);
    ~StochasticRaytracer();

    void defaults();
    const char *getName() const;
    void initialize(const ArrayList<Patch *> *lightPatches) const;

    void
    execute(
        ImageOutputTarget *ip,
        Scene *scene,
        RadianceMethod *radianceMethod,
        ToneMappingContext *toneMapOptions,
        const RenderOptions *renderOptions,
        double epsilon) const;

    bool saveImage(ImageOutputTarget *imageOutputTarget) const;
    void terminate() const;
};

#endif
#endif
