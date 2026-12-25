#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/spatialIndex/BinnedSahSpatialIndex.h"
#include "vsdk/toolkit/environment/geometry/spatialIndex/GridSpatialIndex.h"
#include "vsdk/toolkit/environment/scene/SceneRayQuery.h"

/**
A range test as the test of the grid, that offers primitives one by one

C++ port note: a class nested in SceneRayQuery in the cpp port
*/
class _RangeOfOne : public PrimitiveRayTest {
  private:
    PrimitiveRangeRayTest& rangeTest;
    const BOOLEAN anyHit;

  public:
    _RangeOfOne(PrimitiveRangeRayTest& inTest, BOOLEAN inAnyHit) : rangeTest(inTest), anyHit(inAnyHit) {}
    /// BORROW: `hitTRef`: valid during the call; never deleted here.
    virtual BOOLEAN test(int primitive, double minimumT, double maximumT, double* hitTRef)
    {
        int position = 0;
        *hitTRef = maximumT;
        return rangeTest.testRange(primitive, 1, minimumT, *hitTRef, anyHit, position);
    }
};

SpatialQueryResult SceneRayQuery::traceRanges(const PreparedScene& scene, const Ray& ray, double minimumT,
    double maximumT, SpatialQueryMode::Value mode, PrimitiveRangeRayTest& test, SpatialIndexWorkspace& workspace)
{
    const BOOLEAN any = mode == SpatialQueryMode::ANY_HIT;
    if ( scene.getIndexMethod() == SceneIndexMethod::WALD2007_BINNED_SAH ) {
        return ((const BinnedSahSpatialIndex*)(scene.getIndex()))->queryRangesWith(
            ray, minimumT, maximumT, mode, test, workspace);
    }
    if ( scene.getIndexMethod() == SceneIndexMethod::VOXEL_GRID ) {
        _RangeOfOne single(test, any);
        return trace(scene, ray, minimumT, maximumT, mode, single, workspace);
    }
    double bestT = maximumT;
    int position = 0;
    const int n = scene.getNumberOfPrimitives();
    workspace.addPrimitiveTests(n);
    if ( n > 0 && test.testRange(0, n, minimumT, bestT, any, position) ) {
        return SpatialQueryResult(position, bestT);
    }
    return SpatialQueryResult();
}

SpatialQueryResult SceneRayQuery::trace(const PreparedScene& scene, const Ray& ray, double minimumT,
    double maximumT, SpatialQueryMode::Value mode, PrimitiveRayTest& test, SpatialIndexWorkspace& workspace)
{
    if ( scene.getIndexMethod() == SceneIndexMethod::WALD2007_BINNED_SAH ) {
        return ((const BinnedSahSpatialIndex*)(scene.getIndex()))->query(
            ray, minimumT, maximumT, mode, test, workspace);
    }

    // Every primitive, or only the ones a grid can not hold
    const BOOLEAN grid = scene.getIndexMethod() == SceneIndexMethod::VOXEL_GRID;
    SpatialQueryResult result;
    double bestT = maximumT;
    const int n = grid ? (int)scene.getUnboundedPrimitives().size() : scene.getNumberOfPrimitives();
    for ( int i = 0; i < n; i++ ) {
        const int primitive = grid ? scene.getUnboundedPrimitives().get(i) : i;
        double hitT;
        if ( test.test(primitive, minimumT, bestT, &hitT) ) {
            bestT = hitT;
            result = SpatialQueryResult(primitive, hitT);
            if ( mode == SpatialQueryMode::ANY_HIT ) {
                workspace.addPrimitiveTests(i + 1);
                return result;
            }
        }
    }
    workspace.addPrimitiveTests(n);
    if ( grid ) {
        const SpatialQueryResult gridResult = ((const GridSpatialIndex*)(scene.getIndex()))->query(
            ray, minimumT, bestT, mode, test, workspace);
        if ( gridResult.hasHit() ) {
            return gridResult;
        }
    }
    return result;
}
