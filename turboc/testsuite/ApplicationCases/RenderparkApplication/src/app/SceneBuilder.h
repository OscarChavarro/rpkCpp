#ifndef __SCENE_BUILDER__
#define __SCENE_BUILDER__

#include "vsdk/toolkit/scene/Scene.h"
#include "vsdk/toolkit/io/geometry/mgf/MgfReaderConfiguration.h"
#include "vsdk/toolkit/scene/RadianceMethod.h"
#include "vsdk/toolkit/scene/builder/MgfRpkSceneBuilder.h"
#include "vsdk/toolkit/common/color/toneMapping/ToneMappingContext.h"

class SceneBuilder {
  private:
    static void sceneBldPtchAccumStats(
        Patch *patch,
        double *powerSum,
        double *reflectivitySum,
        double *totalArea,
        ColorRgb *maxSelfEmittedRadiance,
        ColorRgb *maxSelfEmittedPower);
    static void sceneBuilderComputeStats(Scene *scene);
    static void sceneBldAddBgTLightSrcList(Scene *scene);
    static void sceBldAddPtcTLigSrcLisIfLigSrc(ArrayList<Patch *> *lights, Patch *patch);
    static void sceneBldFillLightSrcPtchList(Scene *scene);
    static RpkGeometry *sceneBldCreateClustHier(const ArrayList<Patch *> *patches, double epsilon);
    static void sceneBuilderPatchList(const ArrayList<RpkGeometry *> *geometryList, ArrayList<Patch *> *patchList);
    static void sceneBldFillFcsBackPntrs(const ArrayList<RpkGeometry *> *geometryList);
    static bool sceneBldValReadFile(const char *fileName, const char *fileRole);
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
