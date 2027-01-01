#include <cstdlib>

#include "vsdk/toolkit/environment/geometry/elements/Numeric.h"

/**
Original version by Vincent Masselus adapted by Pieter Peers (2001-06-01)
*/


#ifdef RAYTRACING_ENABLED
#include "java/lang/System.h"
#include "vsdk/toolkit/raycasting/common/Raytools.h"
#include "vsdk/toolkit/raycasting/common/BoxFilter.h"
#include "vsdk/toolkit/raycasting/common/TentFilter.h"
#include "vsdk/toolkit/raycasting/common/NormalFilter.h"
#include "vsdk/toolkit/raycasting/simple/RayMatter.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/pseudoRandomNumberGeneration/Rand48.h"
#include "vsdk/toolkit/raycasting/common/RayTracingTime.h"

RayMatter *RayMatter::rayMatter = nullptr;
constexpr char RayMatter::NAME[];

RayMatter::RayMatter(
    ScreenBuffer *screen,
    const CameraRaySampler *camera,
    RayMatterState &inRayMatterState,
    ToneMappingContext *toneMapOptions):
    rayMatterState(inRayMatterState)
{
    if ( screen == nullptr ) {
        screenBuffer = new ScreenBuffer(nullptr, camera, toneMapOptions);
        doDeleteScreen = false;
    } else {
        screenBuffer = screen;
        screenBuffer->setToneMappingContext(toneMapOptions);
        doDeleteScreen = false;
    }

    pixelFilter = nullptr;
    screenBuffer->setRgbImage(true);
}

RayMatter::~RayMatter() {
    if ( doDeleteScreen ) {
        delete screenBuffer;
    }
    if ( pixelFilter != nullptr ) {
        delete pixelFilter;
    }
}

void
RayMatter::defaults() {
    // Defaults are owned by the caller-provided RayMatterState instance.
}

const char *
RayMatter::getName() const {
    return NAME;
}

void
RayMatter::initialize(const java::ArrayList<Patch *> */*lightPatches*/) const {
}

void
RayMatter::execute(
    ImageOutputTarget *ip,
    Scene *scene,
    RadianceMethod */*radianceMethod*/,
    ToneMappingContext *toneMapOptions,
    bool /*smoothShading*/,
    bool /*backfaceCulling*/,
    double epsilon) const
{
    if ( rayMatter != nullptr ) {
        delete rayMatter;
    }
    const CameraRaySampler raySampler(*scene->camera);
    rayMatter = new RayMatter(
        nullptr,
        &raySampler,
        rayMatterState,
        toneMapOptions);
    RayTracingTime tracingTime;
    tracingTime.begin();
    rayMatter->doMatting(&raySampler, scene->getSceneQuery(), scene->getSceneQueryWorkspace(), epsilon);
    tracingTime.end();
    tracingTime.print(getName());
    if ( ip && rayMatter != nullptr ) {
        rayMatter->save(ip);
    }
}

bool
RayMatter::saveImage(ImageOutputTarget *imageOutputTarget) const {
    if ( rayMatter == nullptr ) {
        return false;
    }

    rayMatter->save(imageOutputTarget);
    return true;
}

void
RayMatter::terminate() const {
    if ( rayMatter != nullptr ) {
        delete rayMatter;
    }
    rayMatter = nullptr;
}

void
RayMatter::createFilter() {
    if ( pixelFilter != nullptr ) {
        delete pixelFilter;
        pixelFilter = nullptr;
    }

    if ( rayMatterState.filter == RayMatterFilterType::BOX_FILTER ) {
        pixelFilter = new BoxFilter;
    }
    if ( rayMatterState.filter == RayMatterFilterType::TENT_FILTER ) {
        pixelFilter = new TentFilter;
    }
    if ( rayMatterState.filter == RayMatterFilterType::GAUSS_FILTER ) {
        pixelFilter = new NormalFilter;
    }
    if ( rayMatterState.filter == RayMatterFilterType::GAUSS2_FILTER ) {
        pixelFilter = new NormalFilter(0.5, 1.5);
    }
}

void
RayMatter::doMatting(const CameraRaySampler *camera, const SceneQuery *sceneQuery, SceneQueryWorkspace *sceneWorldSceneQueryWorkspace, double epsilon) {
    unsigned short rayMatterRngState[3] = {0x1234, 0x5678, 0x9ABC};

    createFilter();

    // Main loop for ray matter
    for ( int y = 0; y < static_cast<int>(camera->getViewportYSize()); y++ ) {
        for ( int x = 0; x < static_cast<int>(camera->getViewportXSize()); x++ ) {
            double hits = 0;

            for ( int i = 0; i < rayMatterState.samplesPerPixel; i++ ) {
                // Uniform random var
                double dx = Rand48::erand48(rayMatterRngState);
                double dy = Rand48::erand48(rayMatterRngState);

                // Insert non-uniform sampling here
                if ( pixelFilter != nullptr ) {
                    pixelFilter->sample(&dx, &dy);
                }

                // Generate ray
                Ray ray;
                ray.setOrigin(camera->getEyePosition());
                ray.setDirection(screenBuffer->getPixelVector(x, y, static_cast<double>(dx), static_cast<double>(dy)));
                ray.setDirection(ray.getDirection().normalized(epsilon));

                // Check if hit
                if ( RayTools::findRayIntersection(sceneQuery, sceneWorldSceneQueryWorkspace, &ray, nullptr, nullptr, nullptr, epsilon) != nullptr ) {
                    hits++;
                }
            }

            // Add matte value to screen buffer
            double value = (hits / static_cast<double>(rayMatterState.samplesPerPixel));
            if ( value > 1.0 ) {
                value = 1.0;
            }

            ColorRgb matte(value, value, value);
            screenBuffer->add(x, y, matte);
        }

        screenBuffer->renderScanline(y);
    }
}

void
RayMatter::display() {
    screenBuffer->render();
}

void
RayMatter::save(ImageOutputTarget *ip) {
    screenBuffer->writeFile(ip);
}

#endif
