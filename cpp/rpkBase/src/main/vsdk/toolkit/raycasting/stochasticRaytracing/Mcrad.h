/**
Monte Carlo radiosity
*/

#ifndef __MCRAD__
#define __MCRAD__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/elements/RpkElement.h"
#include "vsdk/toolkit/environment/geometry/patchHierarchy/RpkGeometry.h"
#include "vsdk/toolkit/environment/geometry/elements/Patch.h"
#include "vsdk/toolkit/environment/geometry/elements/RpkVertex.h"
#include "vsdk/toolkit/scene/Scene.h"
#include "vsdk/toolkit/scene/RadianceMethod.h"

class StochasticRadiosityElement;

class Mcrad final {
  private:
    static void monteCarloRadiosityInitPatch(const Patch *patch);
    static void monteCarloRadiosityPullImportances(RpkElement *element);
    static void monteCarloRadiosityAccumulateImportances(const StochasticRadiosityElement *elem);
    static bool monteCarloRadiosityVisitChildren(
        const RpkElement *element,
        void (*visit)(RpkElement *, const FaceVisibilityTable *),
        const FaceVisibilityTable *faceVisibility);
    static void monteCarloRadiosityUpdateImportance(RpkElement *element, const FaceVisibilityTable *faceVisibility);
    static void monteCarloRadiosityReInitImportance(RpkElement *element, const FaceVisibilityTable *faceVisibility);
    static double monteCarloRadiosityDetermineAreaFraction(
        const java::ArrayList<Patch *> *scenePatches,
        const java::ArrayList<RpkGeometry *> *sceneGeometries);
    static void monteCarloRadiosityDetermineInitialNrRays(
        const java::ArrayList<Patch *> *scenePatches,
        const java::ArrayList<RpkGeometry *> *sceneGeometries);
    static ColorRgb monteCarloRadiosityInterpolatedReflectanceAtPoint(
        const StochasticRadiosityElement *leaf,
        double u,
        double v);

  public:
    // The parts of monteCarloRadiosityGetRadiance that the GPU takes from the
    // host (cpp/rpkVulkan)
    static ColorRgb monteCarloRadiosityDiffuseReflectanceAtPoint(const Patch *patch, double u, double v, double epsilon);
    static ColorRgb vertexReflectance(const RpkVertex *vertex);
    static double monteCarloRadiosityScalarReflectance(const Patch *patch, double epsilon);
    static void monteCarloRadiosityDefaults();
    static void monteCarloRadiosityUpdateCpuSecs();
    static RpkElement *monteCarloRadiosityCreatePatchData(Patch *patch);
    static void monteCarloRadiosityDestroyPatchData(Patch *patch);
    static void monteCarloRadiosityPatchComputeNewColor(const Patch *patch, FaceColorTable *faceColors);
    static void monteCarloRadiosityInit();
    static void monteCarloRadiosityUpdateViewImportance(Scene *scene, bool backfaceCulling, double epsilon);
    static void monteCarloRadiosityReInit(Scene *scene, bool backfaceCulling, double epsilon);
    static void monteCarloRadiosityPreStep(Scene *scene, bool backfaceCulling, double epsilon);
    static void monteCarloRadiosityTerminate(const java::ArrayList<Patch *> *scenePatches);
    static ColorRgb monteCarloRadiosityGetRadiance(
        const Patch *patch,
        double u,
        double v,
        Vector3Dd dir,
        bool smoothShading,
        double epsilon);
};

#endif
