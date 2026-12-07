#ifndef __RAY_CASTER__
#define __RAY_CASTER__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/render/RendererConfiguration.h"
#include "vsdk/toolkit/scene/RadianceMethod.h"
#include "vsdk/toolkit/render/ScreenBuffer.h"
#include "vsdk/toolkit/raycasting/common/RayTracer.h"
#include "vsdk/toolkit/environment/camera/CameraRaySampler.h"

class RayCaster final : public RayTracer {
  private:
    static RayCaster *rayCaster;
    static const char *const NAME;
    ScreenBuffer *screenBuffer;
    bool doDeleteScreen;

    static void clipUv(int numberOfVertices, double *u, double *v, double epsilon);

    inline ColorRgb
    getRadianceAtPixel(
        const CameraRaySampler *camera,
        int x,
        int y,
        const Patch *patch,
        const RadianceMethod *radianceMethod,
        const RendererConfiguration *renderOptions,
        double epsilon) const;

  public:
    explicit RayCaster(ScreenBuffer *inScreen, const CameraRaySampler *defaultCamera, ToneMappingContext *toneMapOptions = nullptr);
    ~RayCaster() final;
    void
    render(
        const Scene *scene,
        const RadianceMethod *radianceMethod,
        ToneMappingContext *toneMapOptions,
        const RendererConfiguration *renderOptions,
        double epsilon);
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
