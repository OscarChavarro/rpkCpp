#ifndef CONSTEXPR
#define CONSTEXPR const
#endif

#ifndef __STOCHASTIC_RAYTRACER__
#define __STOCHASTIC_RAYTRACER__


#ifdef RAYTRACING_ENABLED

#include "vsdk/toolkit/raycasting/bidirectionalRaytracing/LightList.h"
#include "vsdk/toolkit/raycasting/common/RayTracer.h"
#include "vsdk/toolkit/raycasting/stochasticRaytracing/StochasticRaytracingConfiguration.h"
#include "vsdk/toolkit/environment/camera/CameraRaySampler.h"

class StochasticRaytracerCallbackData;

class StochasticRaytracer: public RayTracer{
    #define PHOTON_MAP_MIN_DIST ((double)0.02)
    #define PHOTON_MAP_MIN_DIST2 PHOTON_MAP_MIN_DIST * PHOTON_MAP_MIN_DIST

  private:
    static char name[];
    LightList *&lightList;
    StochasticRayTracingState &rayTracingState;
    static ColorRgb stchsRaytrcGetScttrRadn( const CameraRaySampler *camera, const SceneQuery *sceneQuery, SceneQueryWorkspace *sceneSceneQueryWorkspace, RpkBackground *sceneBackground, SimpleRaytracingPathNode *thisNode, StochRaytrConfig *config, StorageReadout readout, RadianceMethod *radianceMethod, bool smoothShading, double epsilon);
    static ColorRgb srGetDirectRadiance( const CameraRaySampler *camera, const SceneQuery *sceneQuery, SceneQueryWorkspace *sceneSceneQueryWorkspace, RpkBackground *sceneBackground, SimpleRaytracingPathNode *prevNode, StochRaytrConfig *config, StorageReadout readout, double epsilon);
    static ColorRgb stochasticRaytracerGetRadiance( const CameraRaySampler *camera, const SceneQuery *sceneQuery, SceneQueryWorkspace *sceneSceneQueryWorkspace, RpkBackground *sceneBackground, SimpleRaytracingPathNode *thisNode, StochRaytrConfig *config, StorageReadout readout, int usedScatterSamples, RadianceMethod *radianceMethod, bool smoothShading, double epsilon);

  public:
    static ColorRgb
    calcPixel( const CameraRaySampler *camera, const SceneQuery *sceneQuery, SceneQueryWorkspace *sceneSceneQueryWorkspace, RpkBackground *sceneBackground, int nx, int ny, StochasticRaytracerCallbackData *data);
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
        bool smoothShading,
        bool backfaceCulling,
        double epsilon) const;

    bool saveImage(ImageOutputTarget *imageOutputTarget) const;
    void terminate() const;
};

#endif
#endif
