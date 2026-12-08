#ifndef __BATCH__
#define __BATCH__

#include "java/io/OutputStream.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/raycasting/common/RayTracer.h"
#include "vsdk/toolkit/scene/RadianceMethod.h"
#include "vsdk/toolkit/environment/geometry/elements/Patch.h"
#include "vsdk/toolkit/scene/Scene.h"
#include "options/BatchOptions.h"
#include "vsdk/toolkit/common/color/toneMapping/ToneMappingContext.h"
#include "RadianceModelWrl.h"

class Batch final {
  private:
    /// The significant digits of the numbers of a saved model, as C's %g
    static const int MODEL_SIGNIFICANT_DIGITS = 6;

    static void addGalerkinLeafFaces(Element *element, const ToneMappingContext &toneMapOptions, RadianceModelWrl *model);
    static BatchOptions batchOptions;
    static const RayTracer *currentRayTracer;


#ifdef RAYTRACING_ENABLED
    static void batchRayTraceSaveImage(
        const char *fileName,
        java::OutputStream *outputStream,
        int isPipe,
        const Scene *scene,
        const RadianceMethod *radianceMethod,
        const RayTracer *rayTracer,
        ToneMappingContext *toneMapOptions,
        const RpkConfiguration *renderOptions);
#endif
    static void batchProcessFile(
        const char *fileName,
        void (*processFileCallback)(
            const char *fileName,
            java::OutputStream *outputStream,
            int isPipe,
            const Scene *scene,
            const RadianceMethod *radianceMethod,
            const RayTracer *rayTracer,
            ToneMappingContext *toneMapOptions,
            const RpkConfiguration *renderOptions),
        const Scene *scene,
        const RadianceMethod *radianceMethod,
        const RayTracer *rayTracer,
        ToneMappingContext *toneMapOptions,
        const RpkConfiguration *renderOptions);
    static void batchSaveRadianceImage(
        const char *fileName,
        java::OutputStream *outputStream,
        int isPipe,
        const Scene *scene,
        const RadianceMethod *radianceMethod,
        const RayTracer *rayTracer,
        ToneMappingContext *toneMapOptions,
        const RpkConfiguration *renderOptions);
    static void batchSaveRadianceModel(
        const char *fileName,
        java::OutputStream *outputStream,
        int isPipe,
        const Scene *scene,
        const RadianceMethod *radianceMethod,
        const RayTracer *rayTracer,
        ToneMappingContext *toneMapOptions,
        const RpkConfiguration *renderOptions);

  public:
    static void batchExecuteRadianceSimulation(
        Scene *scene,
        RadianceMethod *radianceMethod,
        const RayTracer *rayTracer,
        ToneMappingContext *toneMapOptions,
        RpkConfiguration *renderOptions,
        double epsilon);
    static void generalParseOptions(int *argc, char **argv);
    static const BatchOptions *batchGetOptions();
};

#endif
