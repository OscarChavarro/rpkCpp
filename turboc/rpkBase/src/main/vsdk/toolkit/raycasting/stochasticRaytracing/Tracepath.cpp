/**
Random walk generation
*/

#include <stdlib.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/Math.h"
#include "vsdk/toolkit/environment/geometry/elements/Numeric.h"
#include "java/lang/System.h"

#ifdef RAYTRACING_ENABLED


#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/raycasting/stochasticRaytracing/McradP.h"
#include "vsdk/toolkit/raycasting/stochasticRaytracing/Tracepath.h"
#include "vsdk/toolkit/raycasting/stochasticRaytracing/Localline.h"
#include "vsdk/toolkit/raycasting/stochasticRaytracing/StochasticRelaxation.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/pseudoRandomNumberGeneration/Rand48.h"

Tracepath::PatchProbabilityCallback Tracepath::birthProbability = NULL;
double Tracepath::sumProbabilities = 0.0;

/**
Initialises numberOfNodes, nodes allocated to zero and 'nodes' to the NULL pointer
*/
void
Tracepath::initPath(StochasticRaytracingPath *path) {
    path->numberOfNodes = path->nodesAllocated = 0;
    path->nodes = NULL;
}

/**
Sets numberOfNodes to zero (forgets old path, but does not free the memory for the nodes
*/
void
Tracepath::clearPath(StochasticRaytracingPath *path) {
    path->numberOfNodes = 0;
}

/**
Adds a node to the path. Re-allocates more space for the nodes if necessary
*/
void
Tracepath::pathAddNode(StochasticRaytracingPath *path, const Patch *patch, double prob, Vector3Dd inPoint, Vector3Dd outpoint) {
    StochasticRaytracingPathNode *node;

    if ( path->numberOfNodes >= path->nodesAllocated ) {
        StochasticRaytracingPathNode *newNodes = new StochasticRaytracingPathNode[path->nodesAllocated + 20];
        if ( path->nodesAllocated > 0 ) {
            for ( int i = 0; i < path->numberOfNodes; i++ ) {
                // Copy nodes
                newNodes[i] = path->nodes[i];
            }
            delete[] path->nodes;
        }
        path->nodes = newNodes;
        path->nodesAllocated += 20;
    }

    node = &path->nodes[path->numberOfNodes];
    node->patch = patch;
    node->probability = prob;
    node->inPoint = inPoint;
    node->outpoint = outpoint;
    path->numberOfNodes++;
}

/**
Disposes of the memory for storing path nodes
*/
void
Tracepath::freePathNodes(StochasticRaytracingPath *path) {
    if ( path->nodes != NULL ) {
        delete[] path->nodes;
        path->nodes = NULL;
    }
    path->nodesAllocated = 0;
}

/**
Path nodes are filled in 'path', 'path' itself is returned

Traces a random walk originating at 'origin', with birth stochasticJacobiProbability
'globalBirthProbability' (filled in as stochasticJacobiProbability of the origin node: source term
estimation is being suppressed --- survival stochasticJacobiProbability at the origin is
1). Survival stochasticJacobiProbability at other nodes than the origin is calculated by
'survivalProbabilityCallBack()', results are stored in 'path', which should be an
StochasticRaytracingPath, previously initialised by initPath(). If required, photonMapTracePath()
allocates extra space for storing nodes calls to pathAddNode().
freePathNodes() should be called in order to dispose of this memory
when no longer needed
*/
StochasticRaytracingPath *
Tracepath::tracePath(
    const SceneQuery *sceneQuery,
    SceneQueryWorkspace *sceneWorldSceneQueryWorkspace,
    Patch *origin,
    double birthProb,
    PatchProbabilityCallback survivalProbabilityCallBack,
    StochasticRaytracingPath *path,
    double epsilon)
{
    Vector3Dd inPoint(0.0, 0.0, 0.0);
    Vector3Dd outpoint(0.0, 0.0, 0.0);
    const Patch *P = origin;
    double survivalProb;
    Ray ray;
    const RpkRayHit *hit;
    RpkRayHit hitStore;

    StochasticRelaxation::activeState().tracedPaths++;
    clearPath(path);
    pathAddNode(path, origin, birthProb, inPoint, outpoint);
    do {
        StochasticRelaxation::activeState().tracedRays++;
        double xi[4];
        StochasticRelaxation::activeState().getSampler4D().sample4D(((unsigned long)(McradP::topLvlStochRadElem(P)->rayIndex)), xi);
        ray = Localline::mcrGenerateLocalLine(P, xi, epsilon);
        McradP::topLvlStochRadElem(P)->rayIndex++;
        if ( path->numberOfNodes > 1 && StochasticRelaxation::activeState().continuousRandomWalk ) {
            // Scattered ray originates at point of incidence of previous ray
            ray.setOrigin(path->nodes[path->numberOfNodes - 1].inPoint);
        }
        path->nodes[path->numberOfNodes - 1].outpoint = ray.getOrigin();

        hit = Localline::mcrShootRay(sceneQuery, sceneWorldSceneQueryWorkspace, P, &ray, &hitStore, epsilon);
        if ( !hit ) {
            // StochasticRaytracingPath disappears into background
            break;
        }

        P = hit->getPatch();
        survivalProb = survivalProbabilityCallBack(P);
        pathAddNode(path, P, survivalProb, hit->getPoint(), outpoint);
    } while ( Rand48::drand48() < survivalProb ); // Repeat until absorption

    return path;
}

double
Tracepath::patchNormalisedBirthProbability(const Patch *P) {
    return birthProbability(P) / sumProbabilities;
}

/**
Traces 'numberOfPaths' paths with given birth probabilities
*/
void
Tracepath::tracePaths(
    const SceneQuery *sceneQuery,
    SceneQueryWorkspace *sceneWorldSceneQueryWorkspace,
    long numberOfPaths,
    PatchProbabilityCallback birthProbabilityCallBack,
    PatchProbabilityCallback survivalProbabilityCallBack,
    ScorePathCallback scorePathCallBack,
    UpdatePatchCallback updateCallBack,
    const ArrayList<Patch *> *scenePatches,
    double epsilon)
{
    double rnd;
    double pCumulative;
    long pathCount;
    StochasticRaytracingPath path = StochasticRaytracingPath();

    StochasticRelaxation::activeState().prevTracedRays = StochasticRelaxation::activeState().tracedRays;
    birthProbability = birthProbabilityCallBack;

    // Compute sampling probability normalisation factor
    sumProbabilities = 0.0;
    for ( int i = 0; scenePatches != NULL && i < scenePatches->size(); i++ ) {
        const Patch *patch = scenePatches->get(i);
        sumProbabilities += birthProbabilityCallBack(patch);
        Coefficientsmcrad::stchsRadClearCoeff(McradP::getTopLevelPatchReceivedRad(patch), McradP::getTopLevelPatchBasis(patch));
    }
    if ( sumProbabilities < epsilon ) {
        Logger::reportMessage("Tracepath", Logger::WARNING, "tracePaths", "No sources");
        return;
    }

    // Fire off paths from the patches, propagate radiance
    initPath(&path);
    rnd = Rand48::drand48();
    pathCount = 0;
    pCumulative = 0.0;
    for ( int i = 0; scenePatches != NULL && i < scenePatches->size(); i++ ) {
        Patch *patch = scenePatches->get(i);
        double p = birthProbabilityCallBack(patch) / sumProbabilities;
        long paths_this_patch = ((int)(Math::floor((pCumulative + p) * ((double)(numberOfPaths)) + rnd))) - pathCount;
        for ( int j = 0; j < paths_this_patch; j++ ) {
            tracePath(sceneQuery, sceneWorldSceneQueryWorkspace, patch, p, survivalProbabilityCallBack, &path, epsilon);
            scorePathCallBack(&path, numberOfPaths, patchNormalisedBirthProbability);
        }
        pCumulative += p;
        pathCount += paths_this_patch;
    }

    System::err.printf("\n");
    freePathNodes(&path);

    // updateCallBack radiance, compute new total and un-shot flux
    StochasticRelaxation::activeState().unShotFlux = ColorRgb(0.0, 0.0, 0.0);
    StochasticRelaxation::activeState().unShotYmp = 0.0;
    StochasticRelaxation::activeState().totalFlux = ColorRgb(0.0, 0.0, 0.0);
    StochasticRelaxation::activeState().totalYmp = 0.0;

    for ( int i = 0; scenePatches != NULL && i < scenePatches->size(); i++ ) {
        const Patch *patch = scenePatches->get(i);
        updateCallBack(patch, ((double)(numberOfPaths)) / sumProbabilities);
        const double k = ((double)(M_PI)) * patch->getArea();
        StochasticRelaxation::activeState().unShotFlux = ColorRgb(
            StochasticRelaxation::activeState().unShotFlux.getR() + k * McradP::getTopLevelPatchUnShotRad(patch)[0].getRed(),
            StochasticRelaxation::activeState().unShotFlux.getG() + k * McradP::getTopLevelPatchUnShotRad(patch)[0].getGreen(),
            StochasticRelaxation::activeState().unShotFlux.getB() + k * McradP::getTopLevelPatchUnShotRad(patch)[0].getBlue());
        StochasticRelaxation::activeState().totalFlux = ColorRgb(
            StochasticRelaxation::activeState().totalFlux.getR() + k * McradP::getTopLevelPatchRad(patch)[0].getRed(),
            StochasticRelaxation::activeState().totalFlux.getG() + k * McradP::getTopLevelPatchRad(patch)[0].getGreen(),
            StochasticRelaxation::activeState().totalFlux.getB() + k * McradP::getTopLevelPatchRad(patch)[0].getBlue());
    }
}

#endif
