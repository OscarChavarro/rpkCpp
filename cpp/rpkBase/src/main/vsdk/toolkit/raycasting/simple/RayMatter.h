#ifndef __RAY_MATTER__
#define __RAY_MATTER__

#include "vsdk/toolkit/render/RendererConfiguration.h"

#ifdef RAYTRACING_ENABLED

#include "vsdk/toolkit/raycasting/common/PixelFilter.h"
#include "vsdk/toolkit/render/ScreenBuffer.h"
#include "vsdk/toolkit/raycasting/common/RayTracer.h"
#include "vsdk/toolkit/raycasting/simple/RayMatterState.h"
#include "vsdk/toolkit/raycasting/simple/RayMatterFilterType.h"
#include "vsdk/toolkit/environment/camera/CameraRaySampler.h"

class RayMatter final : public RayTracer {
  private:
    static RayMatter *rayMatter;
    static constexpr char NAME[] = "Ray Matting";
    ScreenBuffer *screenBuffer;
    PixelFilter *pixelFilter;
    bool doDeleteScreen;
    RayMatterState &rayMatterState;

  public:
    explicit RayMatter(
        ScreenBuffer *screen,
        const CameraRaySampler *camera,
        RayMatterState &inRayMatterState,
        ToneMappingContext *toneMapOptions = nullptr);
    ~RayMatter() final;

    void createFilter();
    void doMatting(const CameraRaySampler *camera, const SceneQuery *sceneQuery, SceneQueryWorkspace *sceneWorldSceneQueryWorkspace, double epsilon);
    void display();
    void save(ImageOutputTarget *ip);

    void defaults() final;
    const char *getName() const final;
    void initialize(const java::ArrayList<Patch *> *lightPatches) const final;

    void
    execute(
        ImageOutputTarget *ip,
        Scene *scene,
        RadianceMethod *radianceMethod,
        ToneMappingContext *toneMapOptions,
        const RendererConfiguration *renderOptions,
        double epsilon) const final;

    bool saveImage(ImageOutputTarget *imageOutputTarget) const final;
    void terminate() const;
};

#endif
#endif
