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

class Mcrad {
  private:
    static void monteCarloRadiosityInitPatch(const Patch *patch);
    static void mntCarloRadPullImps(RpkElement *element);
    static void mntCarloRadAccumImps(const StochasticRadiosityElement *elem);
    static bool mntCarloRadVisitChildren(
        const RpkElement *element,
        void (*visit)(RpkElement *, const FaceVisibilityTable *),
        const FaceVisibilityTable *faceVisibility);
    static void mntCarloRadUpdImp(RpkElement *element, const FaceVisibilityTable *faceVisibility);
    static void mntCarloRadReInitImp(RpkElement *element, const FaceVisibilityTable *faceVisibility);
    static double mntCarloRadDetAreaFrac(
        const ArrayList<Patch *> *scenePatches,
        const ArrayList<RpkGeometry *> *sceneGeometries);
    static void mntCarloRadDetInitNrRays(
        const ArrayList<Patch *> *scenePatches,
        const ArrayList<RpkGeometry *> *sceneGeometries);
    static ColorRgb mntCarloRadDffsReflAPnt(const Patch *patch, double u, double v, double epsilon);
    static ColorRgb vertexReflectance(const RpkVertex *vertex);
    static ColorRgb mntCarloRadInterpReflAPnt( const StochasticRadiosityElement *leaf, double u, double v);

  public:
    static double mntCarloRadSclrRefl(const Patch *patch, double epsilon);
    static void monteCarloRadiosityDefaults();
    static void mntCarloRadUpdCpuSecs();
    static RpkElement *mntCarloRadCreatePtchData(Patch *patch);
    static void mntCarloRadDestroyPtchData(Patch *patch);
    static void mntCarloRadPtchCompNewClr(const Patch *patch, FaceColorTable *faceColors);
    static void monteCarloRadiosityInit();
    static void mntCarloRadUpdViewImp(Scene *scene, bool backfaceCulling, double epsilon);
    static void monteCarloRadiosityReInit(Scene *scene, bool backfaceCulling, double epsilon);
    static void monteCarloRadiosityPreStep(Scene *scene, bool backfaceCulling, double epsilon);
    static void monteCarloRadiosityTerminate(const ArrayList<Patch *> *scenePatches);
    static ColorRgb monteCarloRadiosityGetRadiance(
        const Patch *patch,
        double u,
        double v,
        Vector3Dd dir,
        bool smoothShading,
        double epsilon);
};

#endif
