/**
Random walk generation
*/

#ifndef __TRACEPATH__
#define __TRACEPATH__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/raycasting/stochasticRaytracing/StochasticRaytracingPathNode.h"
#include "vsdk/toolkit/raycasting/stochasticRaytracing/StochasticRaytracingPath.h"

class Tracepath final {
  public:
    using PatchProbabilityCallback = double (*)(const Patch *patch);
    using ScorePathCallback = void (*)(const StochasticRaytracingPath *, long numberOfPaths, PatchProbabilityCallback birthProb);
    using UpdatePatchCallback = void (*)(const Patch *patch, double w);

  private:
    static PatchProbabilityCallback birthProbability;
    static double sumProbabilities;

    static void initPath(StochasticRaytracingPath *path);
    static void clearPath(StochasticRaytracingPath *path);
    static void pathAddNode(StochasticRaytracingPath *path, const Patch *patch, double probability, Vector3Dd inPoint, Vector3Dd outpoint);
    static void freePathNodes(StochasticRaytracingPath *path);
    static StochasticRaytracingPath *tracePath(
        const SceneQuery *sceneQuery,
        SceneQueryWorkspace *sceneWorldSceneQueryWorkspace,
        Patch *origin,
        double birthProb,
        PatchProbabilityCallback survivalProbabilityCallBack,
        StochasticRaytracingPath *path,
        double epsilon);
    static double patchNormalisedBirthProbability(const Patch *patch);

  public:
    static void tracePaths(
        const SceneQuery *sceneQuery,
        SceneQueryWorkspace *sceneWorldSceneQueryWorkspace,
        long numberOfPaths,
        PatchProbabilityCallback birthProbabilityCallBack,
        PatchProbabilityCallback survivalProbabilityCallBack,
        ScorePathCallback scorePathCallBack,
        UpdatePatchCallback updateCallBack,
        const java::ArrayList<Patch *> *scenePatches,
        double epsilon);
};

#endif
