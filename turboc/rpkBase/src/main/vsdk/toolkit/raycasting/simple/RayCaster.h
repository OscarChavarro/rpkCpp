#ifndef __RAY_CASTER__
#define __RAY_CASTER__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/scene/RadianceMethod.h"
#include "vsdk/toolkit/scene/builder/ScreenBuffer.h"
#include "vsdk/toolkit/raycasting/common/RayTracer.h"
#include "vsdk/toolkit/environment/camera/CameraRaySampler.h"

class RayCaster: public RayTracer{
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
        bool smoothShading,
        double epsilon) const;

  public:
    explicit RayCaster(ScreenBuffer *inScreen, const CameraRaySampler *defaultCamera, ToneMappingContext *toneMapOptions = NULL);
    ~RayCaster();
    void
    render(
        const Scene *scene,
        const RadianceMethod *radianceMethod,
        ToneMappingContext *toneMapOptions,
        bool smoothShading,
        bool backfaceCulling,
        double epsilon);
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
