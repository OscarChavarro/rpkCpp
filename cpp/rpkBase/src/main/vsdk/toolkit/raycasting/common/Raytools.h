/**
Some utility routines for ray intersections and for statistics
*/

#ifndef __RAYTOOLS__
#define __RAYTOOLS__

#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/material/PhongBidirectionalScatteringDistributionFunction.h"
#include "vsdk/toolkit/environment/geometry/elements/Patch.h"
#include "vsdk/toolkit/environment/camera/CameraRaySampler.h"
#include "vsdk/toolkit/scene/SceneQuery.h"
#include "vsdk/toolkit/raycasting/common/SimpleRaytracingPathNode.h"

class RayTools {
  private:
    static int pathFrontHitFlags();
    static void countRay(SceneQueryWorkspace *workspace);

    static RpkRayHit *
    traceWorld(
        const SceneQuery *sceneQuery,
        SceneQueryWorkspace *sceneWorldSceneQueryWorkspace,
        Ray *ray,
        const Patch *patch,
        unsigned int flags,
        const Patch *extraPatch,
        RpkRayHit *hitStore,
        double epsilon);

  public:
    static RpkRayHit *
    findRayIntersection(
        const SceneQuery *sceneQuery,
        SceneQueryWorkspace *sceneWorldSceneQueryWorkspace,
        Ray *ray,
        const Patch *patch,
        const PhongBidirectionalScatteringDistributionFunction *currentBsdf,
        RpkRayHit *hitStore,
        double epsilon);

    static bool
    pathNodesVisible(
        const SceneQuery *sceneQuery,
        SceneQueryWorkspace *sceneWorldSceneQueryWorkspace,
        const SimpleRaytracingPathNode *node1,
        const SimpleRaytracingPathNode *node2,
        double epsilon);

    static bool
    eyeNodeVisible(
        const CameraRaySampler *camera,
        const SceneQuery *sceneQuery,
        SceneQueryWorkspace *sceneWorldSceneQueryWorkspace,
        const SimpleRaytracingPathNode *eyeNode,
        const SimpleRaytracingPathNode *node,
        double *pixX,
        double *pixY,
        double epsilon);
};

#endif
