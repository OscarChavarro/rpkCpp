#ifndef CONSTEXPR
#define CONSTEXPR const
#endif

#ifndef __RANDOM_WALK_RADIANCE_METHOD__
#define __RANDOM_WALK_RADIANCE_METHOD__

#include "vsdk/toolkit/scene/Camera.h"
#include "vsdk/toolkit/scene/RadianceMethod.h"
#include "vsdk/toolkit/scene/SceneQuery.h"
#include "vsdk/toolkit/raycasting/stochasticRaytracing/Basismcrad.h"
#include "vsdk/toolkit/raycasting/stochasticRaytracing/ElementHierarchyState.h"
#include "vsdk/toolkit/raycasting/stochasticRaytracing/StochasticRaytracingPath.h"
#include "vsdk/toolkit/raycasting/stochasticRaytracing/StochasticRadiosityElement.h"
#include "vsdk/toolkit/raycasting/stochasticRaytracing/StochasticRelaxation.h"

class RandomWalkRadianceMethod: public RadianceMethod{
  private:
    static const int RANDOM_WALK_STRING_LENGTH = 2000;
    StochasticRelaxation &stochasticRelaxationState;
    ElementHierarchyState &elementHierarchyState;
    StochasticRadiosityBasisState &stochasticRadiosityBasisState;

    static void appendRandomWalkStatsText(char *buffer, int *offset, const char *format, ...);
    static void randomWalkRadiosityPrintStats();
    static double randomWalkRadiosityPatchArea(const Patch *patch);
    static double rndmWalkRadSclrSrcPwr(const Patch *patch);
    static double rndmWalkRadSclrRefl(const Patch *patch);
    static ColorRgbMutable *rndmWalkRadGetSelfEmitRadn(const StochasticRadiosityElement *elem);
    static void randomWalkRadiosityReduceSource(const ArrayList<Patch *> *scenePatches);
    static double randomWalkRadiosityScoreWeight(const StochasticRaytracingPath *path, int nodeIndex);
    static void rndmWalkRadShootScr( const StochasticRaytracingPath *path, long numberOfPaths, double (*birthProbability)(const Patch *patch));
    static void rndmWalkRadShootUpd(const Patch *patch, double w);
    static void rndmWalkRadDShootItrtn(
        const SceneQuery *sceneQuery,
        SceneQueryWorkspace *sceneWorldSceneQueryWorkspace,
        const ArrayList<Patch *> *scenePatches,
        double epsilon);
    static ColorRgb rndmWalkRadDetGthrnCtrlRad(const ArrayList<Patch *> *scenePatches);
    static void rndmWalkRadCllsnGthrnScr( const StochasticRaytracingPath *path, long numberOfPaths, double (*birthProbability)(const Patch *patch));
    static void rndmWalkRadGthrnUpd(const Patch *patch, double w);
    static void rndmWalkRadDGthrnItrtn(
        const SceneQuery *sceneQuery,
        SceneQueryWorkspace *sceneWorldSceneQueryWorkspace,
        const ArrayList<Patch *> *scenePatches,
        double epsilon);
    static void rndmWalkRadUpdSrcIllum(StochasticRadiosityElement *elem, double w);
    static void randomWalkRadiosityDoFirstShot(
        const SceneQuery *sceneQuery,
        SceneQueryWorkspace *sceneWorldSceneQueryWorkspace,
        const ArrayList<Patch *> *scenePatches,
        RenderOptions *renderOptions,
        double epsilon);

  public:
    explicit RandomWalkRadianceMethod( StochasticRelaxation &stochasticRelaxationState, ElementHierarchyState &elementHierarchyState, StochasticRadiosityBasisState &stochasticRadiosityBasisState);
    ~RandomWalkRadianceMethod();
    const char *getRadianceMethodName() const;
    void parseOptions(int *argc, char **argv);
    void initialize(Scene *scene, ToneMappingContext *toneMapOptions);
    bool doStep(Scene *scene, RenderOptions *renderOptions, double epsilon);
    void terminate(ArrayList<Patch *> *scenePatches);
    ColorRgbMutable getRadiance(Camera *camera, const Patch *patch, double u, double v, Vector3Dd dir, const RenderOptions *renderOptions, double epsilon) const;
    Element *createPatchData(Patch *patch);
    void destroyPatchData(Patch *patch);
    char *getStats() const;
};

#endif
