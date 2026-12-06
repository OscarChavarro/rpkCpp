#ifndef __SCENE_BUILDER__
#define __SCENE_BUILDER__

#include "vsdk/toolkit/scene/Scene.h"
#include "vsdk/toolkit/io/context/ParseRuntimeContext.h"
#include "vsdk/toolkit/scene/RadianceMethod.h"
#include "vsdk/toolkit/io/mgfRpk/MgfRpkSceneBuilder.h"
#include "vsdk/toolkit/common/color/toneMapping/ToneMappingContext.h"

class SceneBuilder final {
  private:
    static void sceneBuilderPatchAccumulateStats(
        Patch *patch,
        double *powerSum,
        double *reflectivitySum,
        double *totalArea,
        ColorRgb *maxSelfEmittedRadiance,
        ColorRgb *maxSelfEmittedPower);
    static void sceneBuilderComputeStats(Scene *scene);
    static void sceneBuilderAddBackgroundToLightSourceList(Scene *scene);
    static void sceneBuilderAddPatchToLightSourceListIfLightSource(java::ArrayList<Patch *> *lights, Patch *patch);
    static void sceneBuilderFillLightSourcePatchList(Scene *scene);
    static RpkGeometry *sceneBuilderCreateClusterHierarchy(const java::ArrayList<Patch *> *patches, double epsilon);
    static void sceneBuilderPatchList(const java::ArrayList<RpkGeometry *> *geometryList, java::ArrayList<Patch *> *patchList);
    static void sceneBuilderFillFacesBackPointers(const java::ArrayList<RpkGeometry *> *geometryList);
    static bool sceneBuilderHasExtension(const char *fileName, const char *extension);
    static char *sceneBuilderBuildBinaryFallbackPath(const char *mgfFileName);
    static bool sceneBuilderIsReadableRegularFile(const char *fileName);
    static bool sceneBuilderValidateReadableFile(const char *fileName, const char *fileRole);
    static bool sceneBuilderReadFile(
        const char *fileName,
        ParseRuntimeContext *mgfContext,
        MgfRpkSceneBuilder *mgfSceneBuilder,
        RadianceMethod *radianceMethod,
        Scene *scene,
        ToneMappingContext &toneMapOptions,
        double epsilon);

  public:
    static void sceneBuilderCreateModel(
        const int *argc,
        char *const *argv,
        ParseRuntimeContext *mgfContext,
        MgfRpkSceneBuilder *mgfSceneBuilder,
        RadianceMethod *radianceMethod,
        Scene *scene,
        ToneMappingContext &toneMapOptions,
        double epsilon);
};

#endif
