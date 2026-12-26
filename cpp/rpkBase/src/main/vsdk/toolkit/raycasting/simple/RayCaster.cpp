/**
Ray casting using the polygon visibility buffer for rendering Patch pointers into
a software frame buffer directly.
*/
#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/environment/geometry/elements/Numeric.h"
#include "java/lang/System.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/scene/builder/SoftIdsWrapper.h"
#include "vsdk/toolkit/raycasting/simple/RayCaster.h"
#include "vsdk/toolkit/raycasting/common/RayTracingTime.h"

const char *const RayCaster::NAME = "Ray Casting";
RayCaster *RayCaster::rayCaster = nullptr;

RayCaster::RayCaster(ScreenBuffer *inScreen, const CameraRaySampler *defaultCamera, ToneMappingContext *toneMapOptions) {
    if ( inScreen == nullptr ) {
        screenBuffer = new ScreenBuffer(nullptr, defaultCamera, toneMapOptions);
        doDeleteScreen = true;
    } else {
        screenBuffer = inScreen;
        screenBuffer->setToneMappingContext(toneMapOptions);
        doDeleteScreen = true;
    }
}

RayCaster::~RayCaster() {
    if ( doDeleteScreen ) {
        delete screenBuffer;
    }
}

void
RayCaster::defaults() {
}

const char *
RayCaster::getName() const {
    return NAME;
}

void
RayCaster::initialize(const java::ArrayList<Patch *> */*lightPatches*/) const {
}

void
RayCaster::execute(
    ImageOutputTarget *ip,
    Scene *scene,
    RadianceMethod *radianceMethod,
    ToneMappingContext *toneMapOptions,
    bool smoothShading,
    bool backfaceCulling,
    double epsilon) const
{
    if ( rayCaster != nullptr ) {
        delete rayCaster;
    }
    const CameraRaySampler raySampler(*scene->camera);
    rayCaster = new RayCaster(nullptr, &raySampler, toneMapOptions);
    // The visibility of the pixels (the identifier buffer) and their radiance
    RayTracingTime tracingTime;
    tracingTime.begin();
    rayCaster->render(scene, radianceMethod, toneMapOptions, smoothShading, backfaceCulling, epsilon);
    tracingTime.end();
    tracingTime.print(getName());
    if ( rayCaster != nullptr && ip != nullptr ) {
        rayCaster->save(ip);
    }
}

bool
RayCaster::saveImage(ImageOutputTarget *imageOutputTarget) const {
    if ( !rayCaster ) {
        return false;
    }

    rayCaster->save(imageOutputTarget);
    return true;
}

void
RayCaster::terminate() const {
    if ( rayCaster ) {
        delete rayCaster;
    }
    rayCaster = nullptr;
}

void
RayCaster::clipUv(int numberOfVertices, double *u, double *v, double epsilon) {
    if ( *u > 1.0 - epsilon ) {
        *u = 1.0 - epsilon;
    }
    if ( *v > 1.0 - epsilon ) {
        *v = 1.0 - epsilon;
    }
    if ( numberOfVertices == 3 && (*u + *v) > 1.0 - epsilon ) {
        if ( *u > *v ) {
            *u = 1.0 - *v - epsilon;
        } else {
            *v = 1.0 - *u - epsilon;
        }
    }
    if ( *u < epsilon ) {
        *u = epsilon;
    }
    if ( *v < epsilon ) {
        *v = epsilon;
    }
}

/**
Determines the radiance of the nearest patch visible through the pixel
(x,y). P shall be the nearest patch visible in the pixel.
*/
inline ColorRgb
RayCaster::getRadianceAtPixel(
    const CameraRaySampler *camera,
    int x,
    int y,
    const Patch *patch,
    const RadianceMethod *radianceMethod,
    bool smoothShading,
    double epsilon) const
{
    ColorRgb radiance{};

    if ( radianceMethod != nullptr ) {
        // Ray pointing from the eye through the center of the pixel.
        Ray ray;
        ray.setOrigin(camera->getEyePosition());
        ray.setDirection(screenBuffer->getPixelVector(x, y));
        ray.setDirection(ray.getDirection().normalized(epsilon));

        // Find intersection point of ray with patch
        Vector3Dd point;
        double dist = patch->getNormal().dotProduct(ray.getDirection());
        dist = -(patch->getNormal().dotProduct(ray.getOrigin()) + patch->getPlaneConstant()) / dist;
        point = ray.getOrigin().add(ray.getDirection().multiply(static_cast<double>(dist)));

        // Find surface coordinates of hit point on patch
        double u;
        double v;
        patch->uv(&point, &u, &v);

        // Boundary check is necessary because Z-buffer algorithm does
        // not yield exactly the same result as ray tracing at patch
        // boundaries.
        clipUv(patch->getNumberOfVertices(), &u, &v, epsilon);

        // Reverse ray direction and get radiance emitted at hit point towards the eye
        Vector3Dd dir(-ray.getDirection().x(), -ray.getDirection().y(), -ray.getDirection().z());
        radiance = radianceMethod->getRadiance(camera, patch, u, v, dir, smoothShading, epsilon);
    }
    return radiance;
}

void
RayCaster::render(
    const Scene *scene,
    const RadianceMethod *radianceMethod,
    ToneMappingContext *toneMapOptions,
    bool smoothShading,
    bool backfaceCulling,
    double epsilon)
{
    screenBuffer->setToneMappingContext(toneMapOptions);

    SoftIdsWrapper *idRenderer = new SoftIdsWrapper(scene, backfaceCulling, epsilon);

    long width;
    long height;
    idRenderer->getSize(&width, &height);
    if ( width != screenBuffer->getHRes() || height != screenBuffer->getVRes() ) {
        Logger::reportMessage("RayCaster", Logger::FATAL_ERROR, "RayCaster::render", "ID buffer size doesn't match screen size");
    }

    // This is the main loop for ray-casting
    for ( int y = 0; y < height; y++ ) {
        for ( int x = 0; x < width; x++ ) {
            const Patch *patch = idRenderer->getPatchAtPixel(x, y);
            if ( patch != nullptr ) {
                ColorRgb rad = getRadianceAtPixel(&screenBuffer->getRaySampler(), x, y, patch, radianceMethod, smoothShading, epsilon);
                screenBuffer->add(x, y, rad);
            }
        }

        screenBuffer->renderScanline(y);
    }

    delete idRenderer;
}

void
RayCaster::display() {
    screenBuffer->render();
}

void
RayCaster::save(ImageOutputTarget *ip) {
    screenBuffer->writeFile(ip);
}
