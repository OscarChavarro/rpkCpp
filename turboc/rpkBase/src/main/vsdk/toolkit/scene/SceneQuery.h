#ifndef __SCENE_QUERY__
#define __SCENE_QUERY__

#include "vsdk/toolkit/mathCore/statistics/RenderRayStatistics.h"
#include "vsdk/toolkit/environment/geometry/element/PlanarFaceTable.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/geometry/elements/RayExclusionSet.h"
#include "vsdk/toolkit/environment/geometry/elements/RpkRayHit.h"
#include "vsdk/toolkit/environment/geometry/spatialIndex/SpatialIndexWorkspace.h"
#include "vsdk/toolkit/environment/scene/PreparedScene.h"
#include "vsdk/toolkit/scene/SceneAccelerationMethod.h"
#include "vsdk/toolkit/scene/VoxelGrid.h"
#include "vsdk/toolkit/scene/VoxelGridWorkspace.h"

class Scene;
class SceneQueryWorkspace;

/**
The scene's visibility query: the nearest (or, with RayHitFlag::ANY, some)
face that a ray hits within an interval, through the spatial index chosen by
a SceneAccelerationMethod. Faces are the entries of the scene's face table;
the exact face test, flags and exclusions are RenderPark's Patch::intersect
for every method, so the methods differ only in which faces they test.
An ANY query may return another blocker with each method; its visibility
answer is the same.

Shared, read-only after construction: intersect is const and writes only to
the hit record and the workspace it is given. Built after the face table;
a change of the scene geometry requires a new query.

This class is the adapter between the RenderPark scene and the geometric
kernel of VITRAL: it bakes the face table into a PreparedScene and a table of
their planes and vertices (PlanarFaceTable), and asks its
questions with SceneRayQuery. Primitive i is face i, and i is also its opaque
material index: the material is the one of that face.
*/
class SceneQuery {
  private:
    const Scene *scene;
    SceneAccelerationMethod method;
    VoxelGrid *legacyGrid; // Owned; LEGACY_VOXEL_ACCELERATION only
    PreparedScene preparedScene; // The other methods; empty with the legacy grid
    PlanarFaceTable faces;

    void prepare();

    // Not copyable
    SceneQuery(const SceneQuery &);
    SceneQuery &operator=(const SceneQuery &);

  public:
    SceneQuery(const Scene *inScene, SceneAccelerationMethod inMethod);
    ~SceneQuery();

    /** The option name of a method: legacy, voxel, wald2007, bruteforce */
    static const char *methodName(SceneAccelerationMethod method);

    /** The method of an option name; false when the name is none of them */
    static bool methodFromName(const char *name, SceneAccelerationMethod *method);

    inline SceneAccelerationMethod getMethod() const;
    inline const VoxelGrid *getLegacyGrid() const;
    inline const PreparedScene &getPreparedScene() const;

    /**
    As RenderPark's VoxelGrid::gridIntersect: returns hitStore filled with the
    accepted hit and sets *maximumDistance to its distance, or returns null
    and leaves both unchanged when no face is hit in
    [minimumDistance, *maximumDistance]
    */
    RpkRayHit *intersect(
        Ray *ray,
        double minimumDistance,
        double *maximumDistance,
        int hitFlags,
        RpkRayHit *hitStore,
        const RayExclusionSet &exclusions,
        SceneQueryWorkspace *workspace) const;
};

/**
Per-query scratch of a SceneQuery: the workspace of its index (or of the
legacy grid).

Workspace: mutable, owned by one caller and passed explicitly on every
SceneQuery::intersect call.
*/
class SceneQueryWorkspace {
  private:
    VoxelGridWorkspace *legacyWorkspace; // Owned; legacy grid only
    SpatialIndexWorkspace *indexWorkspace; // Owned; the other methods
    RenderRayStatistics *rayStatistics; // Optional, owned by the caller

    // Not copyable
    SceneQueryWorkspace(const SceneQueryWorkspace &);
    SceneQueryWorkspace &operator=(const SceneQueryWorkspace &);

  public:
    explicit SceneQueryWorkspace(const SceneQuery &query);
    ~SceneQueryWorkspace();

    inline VoxelGridWorkspace *getLegacyWorkspace() const;
    inline SpatialIndexWorkspace *getIndexWorkspace() const;
    inline void setRayStatistics(RenderRayStatistics *statistics);
    inline RenderRayStatistics *getRayStatistics() const;
};

inline SceneAccelerationMethod
SceneQuery::getMethod() const {
    return method;
}

inline const VoxelGrid *
SceneQuery::getLegacyGrid() const {
    return legacyGrid;
}

inline const PreparedScene &
SceneQuery::getPreparedScene() const {
    return preparedScene;
}

inline VoxelGridWorkspace *
SceneQueryWorkspace::getLegacyWorkspace() const {
    return legacyWorkspace;
}

inline SpatialIndexWorkspace *
SceneQueryWorkspace::getIndexWorkspace() const {
    return indexWorkspace;
}

inline void
SceneQueryWorkspace::setRayStatistics(RenderRayStatistics *statistics) {
    rayStatistics = statistics;
}

inline RenderRayStatistics *
SceneQueryWorkspace::getRayStatistics() const {
    return rayStatistics;
}

#endif
