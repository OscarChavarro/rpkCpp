#ifndef __SCENE_BUILDER__
#define __SCENE_BUILDER__

#include "vsdk/toolkit/scene/Scene.h"
#include "vsdk/toolkit/io/geometry/mgf/MgfReaderConfiguration.h"
#include "vsdk/toolkit/scene/RadianceMethod.h"
#include "vsdk/toolkit/scene/builder/MgfRpkSceneBuilder.h"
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
    static bool sceneBuilderValidateReadableFile(const char *fileName, const char *fileRole);
    static bool sceneBuilderReadFile(
        const char *fileName,
        RpkBackground *background,
        const MgfReaderConfiguration &mgfConfiguration,
        MgfRpkSceneBuilder *mgfSceneBuilder,
        RadianceMethod *radianceMethod,
        Scene *scene,
        ToneMappingContext &toneMapOptions,
        double epsilon);

  public:
    /**
    Reads the scene file; the scene takes the background (null: none)
    */
    static void sceneBuilderCreateModel(
        const char *sceneFile,
        RpkBackground *background,
        const MgfReaderConfiguration &mgfConfiguration,
        MgfRpkSceneBuilder *mgfSceneBuilder,
        RadianceMethod *radianceMethod,
        Scene *scene,
        ToneMappingContext &toneMapOptions,
        double epsilon);
};

#endif
