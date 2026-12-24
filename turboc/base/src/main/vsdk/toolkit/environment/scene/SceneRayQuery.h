#ifndef __SCENE_RAY_QUERY__
#define __SCENE_RAY_QUERY__

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/geometry/spatialIndex/PrimitiveRangeRayTest.h"
#include "vsdk/toolkit/environment/geometry/spatialIndex/PrimitiveRayTest.h"
#include "vsdk/toolkit/environment/geometry/spatialIndex/SpatialIndexWorkspace.h"
#include "vsdk/toolkit/environment/geometry/spatialIndex/SpatialQueryMode.h"
#include "vsdk/toolkit/environment/geometry/spatialIndex/SpatialQueryResult.h"
#include "vsdk/toolkit/environment/scene/PreparedScene.h"

/**
The three questions a raytracer asks to a `PreparedScene`. What a hit is
belongs to the integrator, in its `PrimitiveRayTest`: the arithmetic, the
tolerance against self intersections (`minimumT`), the exclusions and the
rule for hits at equal distances.

C++ port note: the queries are templates on the class of the test in the cpp
port. Legacy compilers have no member templates, so here the tests are the
abstract classes `PrimitiveRayTest`, with a virtual call per primitive, and
`PrimitiveRangeRayTest`, with one per range of primitives.

One test object serves one query, or one thread, and so does the workspace.
The scene is only read.

A grid (`VOXEL_GRID`) may offer a primitive once per cell unless the workspace
has the size of `PreparedScene::getWorkspaceSize`: `allCrossings`, and the tests
that accumulate, need a workspace of that size.
*/
class SceneRayQuery {
  private:
    static SpatialQueryResult trace(const PreparedScene& scene, const Ray& ray, double minimumT, double maximumT,
        SpatialQueryMode::Value mode, PrimitiveRayTest& test, SpatialIndexWorkspace& workspace);

    static SpatialQueryResult traceRanges(const PreparedScene& scene, const Ray& ray, double minimumT,
        double maximumT, SpatialQueryMode::Value mode, PrimitiveRangeRayTest& test, SpatialIndexWorkspace& workspace);

  public:
    /**
    `closestHit` for a test that answers many primitives at once, in place of
    a call per primitive. Its `testRange` tests the primitives at the
    positions [first, first + count) of `PreparedScene::getPrimitiveAt`, in this order (the ties depend on it),
    and gives true if one was accepted: its parameter in `inOutBestT` and its
    position. With `anyHit` it ends at the first one. The scene is WALD2007 or
    BRUTE_FORCE (one range), or a grid (ranges of one primitive).
    */
    static SpatialQueryResult closestHitInRanges(const PreparedScene& scene, const Ray& ray, double minimumT,
        double maximumT, PrimitiveRangeRayTest& test, SpatialIndexWorkspace& workspace)
    {
        return traceRanges(scene, ray, minimumT, maximumT, SpatialQueryMode::CLOSEST_HIT, test, workspace);
    }

    /** `anyHit` with a test of ranges, as in `closestHitInRanges` */
    static SpatialQueryResult anyHitInRanges(const PreparedScene& scene, const Ray& ray, double minimumT,
        double maximumT, PrimitiveRangeRayTest& test, SpatialIndexWorkspace& workspace)
    {
        return traceRanges(scene, ray, minimumT, maximumT, SpatialQueryMode::ANY_HIT, test, workspace);
    }

    /** @return the nearest hit in [minimumT, maximumT] that the test accepts */
    static SpatialQueryResult closestHit(const PreparedScene& scene, const Ray& ray, double minimumT,
        double maximumT, PrimitiveRayTest& test, SpatialIndexWorkspace& workspace)
    {
        return trace(scene, ray, minimumT, maximumT, SpatialQueryMode::CLOSEST_HIT, test, workspace);
    }

    /** @return the first hit found that the test accepts: the query ends there */
    static SpatialQueryResult anyHit(const PreparedScene& scene, const Ray& ray, double minimumT,
        double maximumT, PrimitiveRayTest& test, SpatialIndexWorkspace& workspace)
    {
        return trace(scene, ray, minimumT, maximumT, SpatialQueryMode::ANY_HIT, test, workspace);
    }

    /**
    Offers to the visitor every primitive the ray may cross, for the queries
    that read all the crossings (CSG, media, filtered shadows). The visitor is
    a test that gathers what it needs and answers false to go on, or true to
    end the visit.
    @return true if the visitor ended the visit
    */
    static BOOLEAN allCrossings(const PreparedScene& scene, const Ray& ray, double minimumT,
        double maximumT, PrimitiveRayTest& visitor, SpatialIndexWorkspace& workspace)
    {
        return trace(scene, ray, minimumT, maximumT, SpatialQueryMode::ANY_HIT, visitor, workspace).hasHit();
    }
};

#endif
