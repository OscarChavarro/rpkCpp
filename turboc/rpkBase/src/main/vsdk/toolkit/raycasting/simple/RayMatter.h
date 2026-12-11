#ifndef CONSTEXPR
#define CONSTEXPR const
#endif

#ifndef __RAY_MATTER__
#define __RAY_MATTER__


#ifdef RAYTRACING_ENABLED

#include "vsdk/toolkit/raycasting/common/PixelFilter.h"
#include "vsdk/toolkit/scene/builder/ScreenBuffer.h"
#include "vsdk/toolkit/raycasting/common/RayTracer.h"
#include "vsdk/toolkit/raycasting/simple/RayMatterState.h"
#include "vsdk/toolkit/raycasting/simple/RayMatterFilterType.h"
#include "vsdk/toolkit/environment/camera/CameraRaySampler.h"

#define RAY_MATTER_NAME "Ray Matting"

class RayMatter: public RayTracer{
  private:
    static RayMatter *rayMatter;
    ScreenBuffer *screenBuffer;
    PixelFilter *pixelFilter;
    bool doDeleteScreen;
    RayMatterState &rayMatterState;

  public:
    explicit RayMatter( ScreenBuffer *screen, const CameraRaySampler *camera, RayMatterState &inRayMatterState, ToneMappingContext *toneMapOptions = NULL);
    ~RayMatter();

    void createFilter();
    void doMatting(const CameraRaySampler *camera, const SceneQuery *sceneQuery, SceneQueryWorkspace *sceneWorldSceneQueryWorkspace, double epsilon);
    void display();
    void save(ImageOutputTarget *ip);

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
