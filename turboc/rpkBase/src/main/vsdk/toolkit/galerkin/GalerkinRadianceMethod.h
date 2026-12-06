#ifndef CONSTEXPR
#define CONSTEXPR const
#endif

#ifndef __GALERKIN_RADIANCE_METHOD__
#define __GALERKIN_RADIANCE_METHOD__

#include <stdarg.h>

#include "vsdk/toolkit/material/RendererConfiguration.h"
#include "java/lang/String.h"
#include "vsdk/toolkit/scene/Background.h"
#include "vsdk/toolkit/scene/RadianceMethod.h"
#include "vsdk/toolkit/scene/Scene.h"
#include "vsdk/toolkit/scene/SceneQuery.h"
#include "vsdk/toolkit/numericalAnalysis/CubatureRule.h"
#include "vsdk/toolkit/galerkin/GalerkinState.h"
#include "vsdk/toolkit/galerkin/processing/GatheringStrategy.h"

class GalerkinRadianceMethod: public RadianceMethod{
    #define STRING_LENGTH 2000

  private:
    GatheringStrategy *gatheringStrategy;
    ColorRgbMutable computePatchRadiance(const Patch *patch, double u, double v) const;

    static void patchInit(Patch *patch, const DirectPotentialTable *directPotentials, FaceColorTable *faceColors);
    static void updateCpuSecs();
    static String formatToString(const char *format, va_list arguments);
    static void appendStatsText(char *buffer, int *offset, const char *format, ...);

    static ColorRgbMutable
    galerkinGetRadiance(Patch *patch);

    static void
    galerkinSetRadiance(Patch *patch, ColorRgbMutable value);

    static void
    galerkinSetPotential(Patch *patch, double value);

    static void
    galerkinSetUnShotPotential(Patch *patch, double value);

    static void galerkinDestroyClusterHierarchy(GalerkinElement *clusterElement);

  public:
    static GalerkinState galerkinState;
    static void freeMemory();

    static void recomputePatchColor(Patch *patch, FaceColorTable *faceColors);

    GalerkinRadianceMethod();
    ~GalerkinRadianceMethod();
    const char *getRadianceMethodName() const;
    void parseOptions(int *argc, char **argv);
    void initialize(Scene *scene, ToneMappingContext *toneMapOptions);
    bool doStep(Scene *scene, RenderOptions *renderOptions, double epsilon);
    void terminate(ArrayList<Patch *> *scenePatches);
    ColorRgbMutable getRadiance(Camera *camera, const Patch *patch, double u, double v, Vector3Dd dir, const RenderOptions *rendererConfiguration, double epsilon) const;
    Element *createPatchData(Patch *patch);
    void destroyPatchData(Patch *patch);
    char *getStats() const;
    void setStrategy();
};

inline ColorRgbMutable
GalerkinRadianceMethod::galerkinGetRadiance(Patch *patch) {
    return galerkinState.topLevelElement(patch)->getRadiance()[0];
}

inline void
GalerkinRadianceMethod::galerkinSetRadiance(Patch *patch, ColorRgbMutable value) {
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
