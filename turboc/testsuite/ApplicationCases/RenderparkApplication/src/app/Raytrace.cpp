#include "vsdk/toolkit/options/RpkConfiguration.h"

#ifdef RAYTRACING_ENABLED

#include "java/lang/System.h"
#include <string.h>

#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/common/logging/LoggerFormat.h"
#include "vsdk/toolkit/render/Canvas.h"
#include "vsdk/toolkit/raycasting/stochasticRaytracing/StochasticRaytracer.h"
#include "vsdk/toolkit/raycasting/bidirectionalRaytracing/BidirectionalPathRaytracer.h"
#include "vsdk/toolkit/raycasting/bidirectionalRaytracing/LightList.h"
#include "vsdk/toolkit/raycasting/simple/RayCaster.h"
#include "vsdk/toolkit/raycasting/simple/RayMatter.h"
#include "app/Raytrace.h"
#include "app/options/OptionsGroupRaytracing.h"

/**
This routine sets the current raytracing method to be used
*/
void
Raytrace::rayTraceSetMethod(
    const RayTracer *rayTracer,
    const ArrayList<Patch *> *lightSourcePatches,
    LightList *&lightList)
{
    (void) lightList;
    if ( rayTracer != NULL ) {
        rayTracer->initialize(lightSourcePatches);
    }
}

RayTracer *
Raytrace::rayTraceCreateRayTracerFromName(
    const char *rayTracerName,
    const Scene *scene,
    ToneMappingContext *toneMapOptions,
    RayMatterState &rayMatterState,
    BidirectionalPathTracingState &bidirectionalPathState,
    StochasticRayTracingState &stochasticRayTracingState,
    LightList *&lightList)
{
    RayTracer *newRaytracer;
    const CameraRaySampler raySampler(*scene->camera);
    if ( strcmp(rayTracerName, "RayMatting") == 0 ) {
        newRaytracer = new RayMatter(NULL, &raySampler, rayMatterState, toneMapOptions);
    } else if ( strcmp(rayTracerName, "RayCasting") == 0 ) {
        newRaytracer = new RayCaster(NULL, &raySampler, toneMapOptions);
    } else if ( strcmp(rayTracerName, "BidirectionalPathTracing") == 0 ) {
        newRaytracer = new BidirectionalPathRaytracer(bidirectionalPathState, lightList);
    } else if ( strcmp(rayTracerName, "StochasticRaytracing") == 0 ) {
        newRaytracer = new StochasticRaytracer(lightList, stochasticRayTracingState);
    } else {
        newRaytracer = NULL;
    }
    Raytrace::rayTraceSetMethod(newRaytracer, scene->lightSourcePatchList, lightList);

    if ( newRaytracer == NULL && strncasecmp(rayTracerName, "none", 4) != 0 ) {
        Logger::reportMessage("Raytrace", Logger::ERROR, "", LoggerFormat::format("Invalid raytracing method name '%s'", rayTracerName));
    }

    return newRaytracer;
}

RayTracer *
Raytrace::rayTraceCreate(
    const Scene *scene,
    ToneMappingContext *toneMapOptions,
    const char *rayTracerName,
    RayMatterState &rayMatterState,
    BidirectionalPathTracingState &bidirectionalPathState,
    StochasticRayTracingState &stochasticRayTracingState,
    LightList *&lightList)
{
    RayTracer *rayTracer = Raytrace::rayTraceCreateRayTracerFromName(
        rayTracerName,
        scene,
        toneMapOptions,
        rayMatterState,
        bidirectionalPathState,
        stochasticRayTracingState,
        lightList);

    if ( rayTracer != NULL ) {
        rayTracer->defaults();
    }
    return rayTracer;
}

void
Raytrace::rayTraceSaveImage(
    const char *fileName,
    OutputStream *stream,
    int isPipe,
    const Scene * /*scene*/,
    const RayTracer *rayTracer)
{
    long t;

    if ( stream == NULL ) {
        return;
    }

    t = System::nanoTime();

    ImageOutputTarget *img = ImageOutputTarget::create(fileName, stream, isPipe);
    if ( !img ) {
        return;
    }

    if ( rayTracer == NULL ) {
        Logger::reportMessage("Raytrace", Logger::WARNING, "", "No ray tracing method active");
    } else if ( !rayTracer->saveImage(img) ) {
        Logger::reportMessage("Raytrace", Logger::WARNING, "", LoggerFormat::format("No previous %s image available", rayTracer->getName()));
    }

    delete img;

    System::out.printf(
        "Raytrace save image: %g secs.\n",
        ((double)(((double)(System::nanoTime() - t)) / 1000000000.0)));
}

void
Raytrace::rayTraceParseOptions(
        int *argc,
        char **argv,
        char *rayTracerName)
{
    OptionsGroupRaytracing::parse(argc, argv, rayTracerName);
}

void
Raytrace::rayTraceExecute(
    const char *filename,
    OutputStream *stream,
    int isPipe,
    Scene *scene,
    RadianceMethod *radianceMethod,
    const RayTracer *rayTracer,
    ToneMappingContext *toneMapOptions,
    RpkConfiguration *renderOptions,
    double epsilon)
{
    renderOptions->setRenderRayTracedImage(true);
    scene->acceptCameraChange();

    Canvas::canvasPushMode();
    RayTracer::rayTrace(
        filename,
        stream,
        isPipe,
        rayTracer,
        scene,
        radianceMethod,
        toneMapOptions,
        renderOptions->isSmoothShading(),
        renderOptions->isBackfaceCulling(),
        epsilon);
    Canvas::canvasPullMode();
}

#endif
