#ifndef __RAYTRACE__
#define __RAYTRACE__

#include "java/io/OutputStream.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/material/RendererConfiguration.h"
#include "vsdk/toolkit/scene/Scene.h"
#include "vsdk/toolkit/raycasting/common/RayTracer.h"
#include "vsdk/toolkit/raycasting/simple/RayMatterState.h"
#include "vsdk/toolkit/raycasting/bidirectionalRaytracing/BidirectionalPathTracingState.h"
#include "vsdk/toolkit/raycasting/stochasticRaytracing/StochasticRayTracingState.h"
#include "vsdk/toolkit/raycasting/bidirectionalRaytracing/LightList.h"
#include "vsdk/toolkit/common/color/toneMapping/ToneMappingContext.h"

#ifdef RAYTRACING_ENABLED
class Raytrace {
  private:
    static void
    rayTraceSetMethod( const RayTracer *rayTracer, const ArrayList<Patch *> *lightSourcePatches, LightList *&lightList);
    static RayTracer *rayTraceCreateRayTracerFromName( const char *rayTracerName, const Scene *scene, ToneMappingContext *toneMapOptions, RayMatterState &rayMatterState, BidirectionalPathTracingState &bidirectionalPathState, StochasticRayTracingState &stochasticRayTracingState, LightList *&lightList);

  public:
    static RayTracer *rayTraceCreate(
        const Scene *scene,
        ToneMappingContext *toneMapOptions,
        const char *rayTracerName,
        RayMatterState &rayMatterState,
        BidirectionalPathTracingState &bidirectionalPathState,
        StochasticRayTracingState &stochasticRayTracingState,
        LightList *&lightList);
    static void rayTraceSaveImage(
        const char *fileName,
        OutputStream *stream,
        int isPipe,
        const Scene *scene,
        const RayTracer *rayTracer);
    static void rayTraceExecute(
        const char *filename,
        OutputStream *stream,
        int isPipe,
        Scene *scene,
        RadianceMethod *radianceMethod,
        const RayTracer *rayTracer,
        ToneMappingContext *toneMapOptions,
        RenderOptions *renderOptions,
        double epsilon);
    static void rayTraceParseOptions(
            int *argc,
            char **argv,
            char *rayTracerName);
};
#endif

#endif
