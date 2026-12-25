//= References:                                                             =
//= [WALD2007] Wald, Ingo. "On fast Construction of SAH-based Bounding      =
//=     Volume Hierarchies". Proceedings of the 2007 IEEE Symposium on      =
//=     Interactive Ray Tracing, 2007, pp. 33-40.                           =

#include "vsdk/toolkit/common/Entity.h"
#include "vsdk/toolkit/common/memoryManagement/ArrayAllocator.h"
#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/statistics/RaytraceStatistics.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/element/Triangle.h"
#include "vsdk/toolkit/environment/geometry/RayQueryWorkspace.h"
#include "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/BinnedSahTriangleHierarchy.h"
#include "vsdk/toolkit/common/dataStructures/ArrayListStorage.h"

BinnedSahTriangleHierarchy::BinnedSahTriangleHierarchy()
{
}

TriangleMeshAccelerationMethod::Value
BinnedSahTriangleHierarchy::getMethod() const
{
    return TriangleMeshAccelerationMethod::WALD2007_BINNED_SAH;
}

void
BinnedSahTriangleHierarchy::build(const ArrayList<double> &positions,
    const ArrayList<int> &indexes)
{
    const int primitiveCount = (int)(indexes.size() / 3);
    int i;
    recordBuiltMesh(positions, indexes);

    // [WALD2007].3.2 Initial setup: the box of every triangle, computed once.
    ArrayList<double> boxes(6L * (primitiveCount > 0 ? primitiveCount : 1));
    for (i = 0; i < primitiveCount; i++) {
        double lo[3];
        double hi[3];
        triangleBox(positions, indexes, i, lo, hi);
        int a;
        for (a = 0; a < 3; a++) {
            boxes.add(lo[a]);
        }
        for (a = 0; a < 3; a++) {
            boxes.add(hi[a]);
        }
    }
    hierarchy.setArrayAllocator(getArrayAllocator());
    hierarchy.build(boxes);

    // Triangle vertices in leaf order, as the triangle buffer of the shader.
    const ArrayList<int> &order = hierarchy.getPrimitiveOrder();
    getArrayAllocator()->allocateFloat64(leafVertices, 9L * primitiveCount);
    for (i = 0; i < primitiveCount; i++) {
        const int triangle = order.get(i);
        for (int k = 0; k < 3; k++) {
            const int vertex = indexes.get(triangle * 3 + k);
            leafVertices.get(9L * i + 3 * k) = positions.get(vertex * 3);
            leafVertices.get(9L * i + 3 * k + 1) = positions.get(vertex * 3 + 1);
            leafVertices.get(9L * i + 3 * k + 2) = positions.get(vertex * 3 + 2);
        }
    }
}

BOOLEAN
BinnedSahTriangleHierarchy::firstHit(const Ray &ray,
    const ArrayList<double> &positions, const ArrayList<int> &indexes,
    double &outT, double &outU, double &outV, int &outTriangle,
    RayQueryWorkspace *workspaceRef) const
{
    if (builtTriangleCount <= 0 || hierarchy.getNodeCount() == 0) {
        return FALSE;
    }
    /// BORROW: `getStatistics`; valid in this function; never deleted here.
    RaytraceCounters *statisticsRef =
        workspaceRef != 0 ? &workspaceRef->getStatistics() : (RaytraceCounters *)0;
    const BinnedSahHierarchy::RaySlab slab(ray);
    /// BORROW: result of `ArrayListStorage::data`; valid in this function; never deleted here.
    const double *boundsRef = ArrayListStorage<double>::data(hierarchy.getNodeBounds());
    /// BORROW: result of `ArrayListStorage::data`; valid in this function; never deleted here.
    const int *linksRef = ArrayListStorage<int>::data(hierarchy.getNodeLinks());
    /// BORROW: result of `ArrayListStorage::data`; valid in this function; never deleted here.
    const double *vertexArrayRef = ArrayListStorage<double>::data(leafVertices);
    /// BORROW: result of `ArrayListStorage::data`; valid in this function; never deleted here.
    const int *orderArrayRef = ArrayListStorage<int>::data(hierarchy.getPrimitiveOrder());

    // Same initial bound and tie rule as the brute force loop.
    double bestT = 1e308;
    double bestU = 0;
    double bestV = 0;
    int best = -1;

    const double rootDistance = slab.entry(boundsRef, 0, bestT);
    if (rootDistance < 0.0) {
        RaytraceStatistics::recordPrimitiveLevelTraversal(statisticsRef, 0, 0);
        return FALSE;
    }
    // Counted locally, reported once: no shared write per node.
    long int nodeVisits = 0;
    long int triangleTests = 0;
    // Traversal of casTraverseBlas (computeAccelerationStructure.glsl),
    // specialized for triangles: no virtual call per leaf entry.
    // In the heap, not on the stack (32 KB in the DOS programs)
    /// OWN: deleted in this function.
    BinnedSahTraversalWorkspace *temporary = workspaceRef != NULL ?
        (BinnedSahTraversalWorkspace *)NULL : new BinnedSahTraversalWorkspace();
    /// BORROW: workspace of the caller, or `temporary` when it is null; valid in this function;
    /// never deleted here.
    BinnedSahTraversalWorkspace *scratchRef =
        workspaceRef != NULL ? &workspaceRef->getBinnedSah() : temporary;
    /// BORROW: result of `BinnedSahTraversalWorkspace::getNodeStack`; valid in this function; never
    /// deleted here.
    int *nodeStackRef = scratchRef->getNodeStack(BinnedSahTraversalWorkspace::TRIANGLE_LEVEL);
    /// BORROW: result of `BinnedSahTraversalWorkspace::getDistanceStack`; valid in this function;
    /// never deleted here.
    double *distanceStackRef = scratchRef->getDistanceStack(BinnedSahTraversalWorkspace::TRIANGLE_LEVEL);
    int sp = 0;
    nodeStackRef[sp] = 0;
    distanceStackRef[sp] = rootDistance;
    sp++;

    while (sp > 0) {
        sp--;
        // Strictly farther than the closest hit: nothing there can win, not
        // even a tie (which needs t == bestT).
        if (distanceStackRef[sp] > bestT) {
            continue;
        }
        const int node = nodeStackRef[sp];
        const int leftOrFirst = linksRef[2L * node];
        const int count = linksRef[2L * node + 1];
        nodeVisits++;
        if (count > 0) {
            triangleTests += count;
            for (int i = leftOrFirst; i < leftOrFirst + count; i++) {
                /// BORROW: `vertexArrayRef`; valid in this function; never deleted here.
                const double *pRef = vertexArrayRef + 9 * i;
                const Vector3Dd v0(pRef[0], pRef[1], pRef[2]);
                const Vector3Dd v1(pRef[3], pRef[4], pRef[5]);
                const Vector3Dd v2(pRef[6], pRef[7], pRef[8]);
                double t, u, v;
                if (!Triangle::intersectRay(ray, v0, v1, v2, t, u, v)) {
                    continue;
                }
                const int triangle = orderArrayRef[i];
                if (t < bestT || (t == bestT && best >= 0 && triangle < best)) {
                    bestT = t;
                    bestU = u;
                    bestV = v;
                    best = triangle;
                }
            }
            continue;
        }
        int left = leftOrFirst;
        int right = left + 1;
        double dl = slab.entry(boundsRef, left, bestT);
        double dr = slab.entry(boundsRef, right, bestT);
        // Push the farther child first, so the nearer one is visited first.
        if (dl >= 0.0 && dr >= 0.0 && dl < dr) {
            const int swapNode = left;
            left = right;
            right = swapNode;
            const double swapDistance = dl;
            dl = dr;
            dr = swapDistance;
        }
        if (sp + 2 > BinnedSahHierarchy::STACK_SIZE) {
            // Unreachable with MAXIMUM_DEPTH < STACK_SIZE; never give a
            // wrong answer if it happens.
            RaytraceStatistics::recordPrimitiveLevelTraversal(statisticsRef,
                nodeVisits, triangleTests);
            delete temporary;
            return firstHitBruteForce(ray, positions, indexes, outT, outU, outV,
                outTriangle, workspaceRef);
        }
        if (dl >= 0.0) {
            nodeStackRef[sp] = left;
            distanceStackRef[sp] = dl;
            sp++;
        }
        if (dr >= 0.0) {
            nodeStackRef[sp] = right;
            distanceStackRef[sp] = dr;
            sp++;
        }
    }
    RaytraceStatistics::recordPrimitiveLevelTraversal(statisticsRef,
        nodeVisits, triangleTests);
    delete temporary;
    if (best < 0) {
        return FALSE;
    }
    outT = bestT;
    outU = bestU;
    outV = bestV;
    outTriangle = best;
    return TRUE;
}

TriangleAccelerationStructure *
BinnedSahTriangleHierarchy::copy() const
{
    return new BinnedSahTriangleHierarchy(*this);
}

long int
BinnedSahTriangleHierarchy::getNodeCount() const
{
    return hierarchy.getNodeCount();
}

int
BinnedSahTriangleHierarchy::getDepth() const
{
    return hierarchy.getDepth();
}

const BinnedSahHierarchy &
BinnedSahTriangleHierarchy::getHierarchy() const
{
    return hierarchy;
}

int
BinnedSahTriangleHierarchy::getSizeInBytes() const
{
    return TriangleAccelerationStructure::getSizeInBytes() + hierarchy.getSizeInBytes() +
        (int)leafVertices.size() * Entity::DOUBLE_SIZE_IN_BYTES +
        2 * Entity::POINTER_SIZE_IN_BYTES;
}
