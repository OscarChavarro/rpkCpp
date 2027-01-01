#ifndef CONSTEXPR
#define CONSTEXPR const
#endif

#include <stdlib.h>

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

RayMatter *RayMatter::rayMatter = NULL;

RayMatter::RayMatter(
    ScreenBuffer *screen,
    const CameraRaySampler *camera,
    RayMatterState &inRayMatterState,
    ToneMappingContext *toneMapOptions):
    rayMatterState(inRayMatterState)
{
    if ( screen == NULL ) {
        screenBuffer = new ScreenBuffer(NULL, camera, toneMapOptions);
        doDeleteScreen = false;
    } else {
        screenBuffer = screen;
        screenBuffer->setToneMappingContext(toneMapOptions);
        doDeleteScreen = false;
    }

    pixelFilter = NULL;
    screenBuffer->setRgbImage(true);
}

RayMatter::~RayMatter() {
    if ( doDeleteScreen ) {
        delete screenBuffer;
    }
    if ( pixelFilter != NULL ) {
        delete pixelFilter;
    }
}

void
RayMatter::defaults() {
    // Defaults are owned by the caller-provided RayMatterState instance.
}

const char *
RayMatter::getName() const {
    return RAY_MATTER_NAME;
}

void
RayMatter::initialize(const ArrayList<Patch *> */*lightPatches*/) const {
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
    if ( rayMatter != NULL ) {
        delete rayMatter;
    }
    const CameraRaySampler raySampler(*scene->camera);
    rayMatter = new RayMatter(
        NULL,
        &raySampler,
        rayMatterState,
        toneMapOptions);
    rayMatter->doMatting(&raySampler, scene->getSceneQuery(), scene->getSceneQueryWorkspace(), epsilon);
    if ( ip && rayMatter != NULL ) {
        rayMatter->save(ip);
    }
}

bool
RayMatter::saveImage(ImageOutputTarget *imageOutputTarget) const {
    if ( rayMatter == NULL ) {
        return false;
    }

    rayMatter->save(imageOutputTarget);
    return true;
}

void
RayMatter::terminate() const {
    if ( rayMatter != NULL ) {
        delete rayMatter;
    }
    rayMatter = NULL;
}

void
RayMatter::createFilter() {
    if ( pixelFilter != NULL ) {
        delete pixelFilter;
        pixelFilter = NULL;
    }

    if ( rayMatterState.filter == BOX_FILTER ) {
        pixelFilter = new BoxFilter;
    }
    if ( rayMatterState.filter == TENT_FILTER ) {
        pixelFilter = new TentFilter;
    }
    if ( rayMatterState.filter == GAUSS_FILTER ) {
        pixelFilter = new NormalFilter;
    }
    if ( rayMatterState.filter == GAUSS2_FILTER ) {
        pixelFilter = new NormalFilter(0.5, 1.5);
    }
}

void
RayMatter::doMatting(const CameraRaySampler *camera, const SceneQuery *sceneQuery, SceneQueryWorkspace *sceneWorldSceneQueryWorkspace, double epsilon) {
    unsigned short rayMatterRngState[3] = {0x1234, 0x5678, 0x9ABC};

    createFilter();

    // Main loop for ray matter
    for ( int y = 0; y < ((int)(camera->getViewportYSize())); y++ ) {
        for ( int x = 0; x < ((int)(camera->getViewportXSize())); x++ ) {
            double hits = 0;

            for ( int i = 0; i < rayMatterState.samplesPerPixel; i++ ) {
                // Uniform random var
                double dx = Rand48::erand48(rayMatterRngState);
                double dy = Rand48::erand48(rayMatterRngState);

                // Insert non-uniform sampling here
                if ( pixelFilter != NULL ) {
                    pixelFilter->sample(&dx, &dy);
                }

                // Generate ray
                Ray ray;
                ray.setOrigin(camera->getEyePosition());
                ray.setDirection(screenBuffer->getPixelVector(x, y, ((double)(dx)), ((double)(dy))));
                ray.setDirection(ray.getDirection().normalized(epsilon));

                // Check if hit
                if ( RayTools::findRayIntersection(sceneQuery, sceneWorldSceneQueryWorkspace, &ray, NULL, NULL, NULL, epsilon) != NULL ) {
                    hits++;
                }
            }

            // Add matte value to screen buffer
            double value = (hits / ((double)(rayMatterState.samplesPerPixel)));
            if ( value > 1.0 ) {
                value = 1.0;
            }

            ColorRgb matte;
            matte = ColorRgb(value, value, value);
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
