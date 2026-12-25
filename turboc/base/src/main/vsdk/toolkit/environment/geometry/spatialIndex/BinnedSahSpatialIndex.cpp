//= References:                                                             =
//= [WALD2007] Wald, Ingo. "On fast Construction of SAH-based Bounding      =
//=     Volume Hierarchies". Proceedings of the 2007 IEEE Symposium on      =
//=     Interactive Ray Tracing, 2007, pp. 33-40.                           =

#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/dataStructures/ArrayListStorage.h"
#include "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/BinnedSahTraversal.h"
#include "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/BinnedSahTraversalWorkspace.h"
#include "vsdk/toolkit/environment/geometry/spatialIndex/BinnedSahSpatialIndex.h"

// C++ port note: these visitors and the queries are templates on the class of
// the exact test in the cpp port (BinnedSahSpatialIndex.txx); here the test is
// an abstract class

/** Leaf visitor of one query: runs the caller's exact test */
class _BinnedSahQueryVisitor {
  private:
    PrimitiveRayTest &test;
    const double minimumT;
    const BOOLEAN anyHit;
    SpatialQueryResult result;
    long int tests;

  public:
    _BinnedSahQueryVisitor(PrimitiveRayTest &inTest, const double inMinimumT, const BOOLEAN inAnyHit) :
        test(inTest), minimumT(inMinimumT), anyHit(inAnyHit), result(), tests(0)
    {
    }

    inline BOOLEAN visit(const int primitive, double &inOutBestT)
    {
        double hitT;
        tests++;
        if ( test.test(primitive, minimumT, inOutBestT, &hitT) ) {
            inOutBestT = hitT;
            result = SpatialQueryResult(primitive, hitT);
            return anyHit;
        }
        return FALSE;
    }

    /// BORROW: `orderRef`: primitive order array of the hierarchy; valid during the call.
    inline BOOLEAN visitLeaf(const int *orderRef, int first, int count, double &inOutBestT, long int &entryTests)
    {
        return BinnedSahTraversal<_BinnedSahQueryVisitor>::visitPrimitives(*this, orderRef, first, count, inOutBestT, entryTests);
    }

    const SpatialQueryResult &getResult() const { return result; }
    long int getTests() const { return tests; }
};

/** Leaf visitor of one query by ranges: the test receives the positions of the leaf */
class _BinnedSahRangeVisitor {
  private:
    PrimitiveRangeRayTest &test;
    const double minimumT;
    const BOOLEAN anyHit;
    BOOLEAN found;
    int position;

  public:
    _BinnedSahRangeVisitor(PrimitiveRangeRayTest &inTest, const double inMinimumT, const BOOLEAN inAnyHit) :
        test(inTest), minimumT(inMinimumT), anyHit(inAnyHit), found(FALSE), position(-1)
    {
    }

    inline BOOLEAN visitLeaf(const int *, const int first, const int count, double &inOutBestT, long int &entryTests)
    {
        entryTests += count;
        if ( test.testRange(first, count, minimumT, inOutBestT, anyHit, position) ) {
            found = TRUE;
            return anyHit;
        }
        return FALSE;
    }

    BOOLEAN hasHit() const { return found; }
    int getPosition() const { return position; }
};

BinnedSahSpatialIndex::BinnedSahSpatialIndex(
    const ArrayList<double> &boxes,
    const ArrayList<int> &inUnboundedPrimitives,
    const int maximumLeafSize,
    ArrayAllocator *inArrayAllocatorRef) :
    hierarchy(),
    unboundedPrimitives(),
    unbounded(),
    numberOfPrimitives((int)(boxes.size() / 6))
{
    if ( inArrayAllocatorRef != 0 ) {
        hierarchy.setArrayAllocator(inArrayAllocatorRef);
    }
    int i;
    for ( i = 0; i < numberOfPrimitives; i++ ) {
        unbounded.add(0);
    }
    for ( long int u = 0; u < inUnboundedPrimitives.size(); u++ ) {
        const int primitive = inUnboundedPrimitives.get(u);
        if ( primitive >= 0 && primitive < numberOfPrimitives && unbounded.get(primitive) == 0 ) {
            unbounded.get(primitive) = 1;
            unboundedPrimitives.add(primitive);
        }
    }

    // The hierarchy has only the bounded primitives, each with its id
    ArrayList<double> boundedBoxes;
    ArrayList<int> boundedPrimitives;
    for ( i = 0; i < numberOfPrimitives; i++ ) {
        if ( unbounded.get(i) != 0 ) {
            continue;
        }
        for ( int k = 0; k < 6; k++ ) {
            boundedBoxes.add(boxes.get(6L * i + k));
        }
        boundedPrimitives.add(i);
    }
    hierarchy.build(boundedBoxes, maximumLeafSize);
    hierarchy.renumberPrimitives(boundedPrimitives);
}

BinnedSahSpatialIndex::~BinnedSahSpatialIndex()
{
}

int
BinnedSahSpatialIndex::getNumberOfPrimitives() const
{
    return numberOfPrimitives;
}

int
BinnedSahSpatialIndex::getWorkspaceSize() const
{
    return 0;
}

const BinnedSahHierarchy &
BinnedSahSpatialIndex::getHierarchy() const
{
    return hierarchy;
}

SpatialQueryResult
BinnedSahSpatialIndex::queryRangesWith(
    const Ray &ray,
    const double minimumT,
    const double maximumT,
    const SpatialQueryMode::Value mode,
    PrimitiveRangeRayTest &test,
    SpatialIndexWorkspace &workspace) const
{
    _BinnedSahRangeVisitor visitor(test, minimumT, mode == SpatialQueryMode::ANY_HIT);
    const int boundedCount = (int)hierarchy.getPrimitiveOrder().size();
    double bestT = maximumT;
    long int tests = 0;

    const int unboundedCount = (int)unboundedPrimitives.size();
    const BOOLEAN stopped = unboundedCount > 0 &&
        visitor.visitLeaf((const int *)NULL, boundedCount, unboundedCount, bestT, tests);
    if ( !stopped && hierarchy.getNodeCount() > 0 && boundedCount > 0 ) {
        long int nodeVisits = 0;
        BinnedSahTraversalWorkspace &stacks = workspace.getTraversal();
        if ( !BinnedSahTraversal<_BinnedSahRangeVisitor>::traverseNodes(
                 ArrayListStorage<double>::data(hierarchy.getNodeBounds()),
                 ArrayListStorage<int>::data(hierarchy.getNodeLinks()),
                 ArrayListStorage<int>::data(hierarchy.getPrimitiveOrder()),
                 ray, visitor, bestT, nodeVisits, tests,
                 stacks.getNodeStack(BinnedSahTraversalWorkspace::INSTANCE_LEVEL),
                 stacks.getDistanceStack(BinnedSahTraversalWorkspace::INSTANCE_LEVEL)) ) {
            // Stack overflow, as in `query`
            visitor.visitLeaf((const int *)NULL, 0, boundedCount, bestT, tests);
        }
        workspace.addNodeVisits(nodeVisits);
    }
    workspace.addPrimitiveTests(tests);
    if ( !visitor.hasHit() ) {
        return SpatialQueryResult();
    }
    const int position = visitor.getPosition();
    return SpatialQueryResult(position < boundedCount
        ? hierarchy.getPrimitiveOrder().get(position) : unboundedPrimitives.get(position - boundedCount), bestT);
}

SpatialQueryResult
BinnedSahSpatialIndex::query(
    const Ray &ray,
    const double minimumT,
    const double maximumT,
    const SpatialQueryMode::Value mode,
    PrimitiveRayTest &test,
    SpatialIndexWorkspace &workspace) const
{
    _BinnedSahQueryVisitor visitor(test, minimumT, mode == SpatialQueryMode::ANY_HIT);
    double bestT = maximumT;

    BOOLEAN stopped = FALSE;
    for ( long int i = 0; i < unboundedPrimitives.size() && !stopped; i++ ) {
        stopped = visitor.visit(unboundedPrimitives.get(i), bestT);
    }

    if ( !stopped && hierarchy.getNodeCount() > 0 && hierarchy.getPrimitiveOrder().size() > 0 ) {
        long int nodeVisits = 0;
        long int entryTests = 0;
        BinnedSahTraversalWorkspace &stacks = workspace.getTraversal();
        if ( !BinnedSahTraversal<_BinnedSahQueryVisitor>::traverseNodes(
                 ArrayListStorage<double>::data(hierarchy.getNodeBounds()),
                 ArrayListStorage<int>::data(hierarchy.getNodeLinks()),
                 ArrayListStorage<int>::data(hierarchy.getPrimitiveOrder()),
                 ray, visitor, bestT, nodeVisits, entryTests,
                 stacks.getNodeStack(BinnedSahTraversalWorkspace::INSTANCE_LEVEL),
                 stacks.getDistanceStack(BinnedSahTraversalWorkspace::INSTANCE_LEVEL)) ) {
            // Stack overflow (not reachable while MAXIMUM_DEPTH < STACK_SIZE):
            // the bounded primitives are tested linearly instead
            for ( int primitive = 0; primitive < numberOfPrimitives; primitive++ ) {
                if ( unbounded.get(primitive) == 0 && visitor.visit(primitive, bestT) ) {
                    break;
                }
            }
        }
        workspace.addNodeVisits(nodeVisits);
    }

    workspace.addPrimitiveTests(visitor.getTests());
    return visitor.getResult();
}
