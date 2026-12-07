#ifndef __GALERKIN_RADIANCE_METHOD__
#define __GALERKIN_RADIANCE_METHOD__

#include <cstdarg>

#include "java/lang/String.h"
#include "vsdk/toolkit/render/RendererConfiguration.h"
#include "vsdk/toolkit/numericalAnalysis/CubatureRule.h"
#include "vsdk/toolkit/scene/Background.h"
#include "vsdk/toolkit/scene/RadianceMethod.h"
#include "vsdk/toolkit/scene/Scene.h"
#include "vsdk/toolkit/scene/SceneQuery.h"
#include "vsdk/toolkit/galerkin/GalerkinState.h"
#include "vsdk/toolkit/galerkin/GalerkinHierarchyView.h"
#include "vsdk/toolkit/galerkin/processing/GatheringStrategy.h"

class GalerkinRadianceMethod final : public RadianceMethod {
  private:
    static constexpr int STRING_LENGTH = 2000;
    GatheringStrategy *gatheringStrategy;
    GalerkinHierarchyView hierarchyView;
    ColorRgb computePatchRadiance(const Patch *patch, double u, double v) const;

    static void patchInit(Patch *patch, const DirectPotentialTable *directPotentials, FaceColorTable *faceColors);
    static void updateCpuSecs();
    static java::String formatToString(const char *format, va_list arguments);
    static void appendStatsText(char *buffer, int *offset, const char *format, ...);

    static inline ColorRgb
    galerkinGetRadiance(Patch *patch);

    static inline void
    galerkinSetRadiance(Patch *patch, const ColorRgb &value);

    static inline void
    galerkinSetPotential(Patch *patch, double value);

    static inline void
    galerkinSetUnShotPotential(Patch *patch, double value);

    static void galerkinDestroyClusterHierarchy(GalerkinElement *clusterElement);

  public:
    static GalerkinState galerkinState;
    static void freeMemory();

    static void recomputePatchColor(Patch *patch, FaceColorTable *faceColors);

    GalerkinRadianceMethod();
    ~GalerkinRadianceMethod() final;
    const char *getRadianceMethodName() const final;
    void parseOptions(int *argc, char **argv) final;
    void initialize(Scene *scene, ToneMappingContext *toneMapOptions) final;
    bool doStep(Scene *scene, RendererConfiguration *renderOptions, double epsilon) final;
    void terminate(java::ArrayList<Patch *> *scenePatches) final;
    ColorRgb getRadiance(const CameraRaySampler *camera, const Patch *patch, double u, double v, Vector3Dd dir, const RendererConfiguration *rendererConfiguration, double epsilon) const final;
    Element *createPatchData(Patch *patch) final;
    void destroyPatchData(Patch *patch) final;
    char *getStats() const final;
    const RadianceHierarchyView *getHierarchyView() const final;
    void setStrategy();
};

inline ColorRgb
GalerkinRadianceMethod::galerkinGetRadiance(Patch *patch) {
    return galerkinState.topLevelElement(patch)->getRadiance()[0];
}

inline void
GalerkinRadianceMethod::galerkinSetRadiance(Patch *patch, const ColorRgb &value) {
    galerkinState.topLevelElement(patch)->getRadiance()[0] = value;
}

inline void
GalerkinRadianceMethod::galerkinSetPotential(Patch *patch, double value) {
    galerkinState.topLevelElement(patch)->setPotential(value);
}

inline void
GalerkinRadianceMethod::galerkinSetUnShotPotential(Patch *patch, double value) {
    galerkinState.topLevelElement(patch)->setUnShotPotential(value);
}

#endif
