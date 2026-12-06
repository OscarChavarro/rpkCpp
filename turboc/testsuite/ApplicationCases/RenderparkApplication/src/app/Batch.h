#ifndef __BATCH__
#define __BATCH__

#include "java/io/OutputStream.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/raycasting/common/RayTracer.h"
#include "vsdk/toolkit/scene/RadianceMethod.h"
#include "vsdk/toolkit/environment/geometry/elements/Patch.h"
#include "vsdk/toolkit/scene/Scene.h"
#include "app/options/BatchOptions.h"
#include "vsdk/toolkit/common/color/toneMapping/ToneMappingContext.h"
#include "vsdk/toolkit/io/wrl/VrmlFaceSet.h"

class Batch {
  private:
    static void addGalerkinLeafFaces(Element *element, const ToneMappingContext &toneMapOptions, VrmlFaceSet *faceSet);
    static BatchOptions batchOptions;
    static const RayTracer *currentRayTracer;

#ifdef RAYTRACING_ENABLED
    static void batchRayTraceSaveImage( const char *fileName, OutputStream *outputStream, int isPipe, const Scene *scene, const RadianceMethod *radianceMethod, const RayTracer *rayTracer, ToneMappingContext *toneMapOptions, const RenderOptions *renderOptions);
#endif
    static void batchProcessFile( const char *fileName, void (*processFileCallback)( const char *fileName, OutputStream *outputStream, int isPipe, const Scene *scene, const RadianceMethod *radianceMethod, const RayTracer *rayTracer, ToneMappingContext *toneMapOptions, const RenderOptions *renderOptions), const Scene *scene, const RadianceMethod *radianceMethod, const RayTracer *rayTracer, ToneMappingContext *toneMapOptions, const RenderOptions *renderOptions);
    static void batchSaveRadianceImage( const char *fileName, OutputStream *outputStream, int isPipe, const Scene *scene, const RadianceMethod *radianceMethod, const RayTracer *rayTracer, ToneMappingContext *toneMapOptions, const RenderOptions *renderOptions);
    static void batchSaveRadianceModel( const char *fileName, OutputStream *outputStream, int isPipe, const Scene *scene, const RadianceMethod *radianceMethod, const RayTracer *rayTracer, ToneMappingContext *toneMapOptions, const RenderOptions *renderOptions);

  public:
    static void batchExecuteRadianceSimulation(
        Scene *scene,
        RadianceMethod *radianceMethod,
        const RayTracer *rayTracer,
        ToneMappingContext *toneMapOptions,
        RenderOptions *renderOptions,
        double epsilon);
    static void generalParseOptions(int *argc, char **argv);
    static const BatchOptions *batchGetOptions();
};

#endif
