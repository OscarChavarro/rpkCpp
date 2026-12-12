#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/contourHierarchy/_FilledRegion.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/contourHierarchy/_FilledRegionFinder.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/contourHierarchy/_IndexedVertex.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/monotoneDecomposition/MonotoneDecompositionTriangulator.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/TriangulationConstraints.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/_ConstrainedFaceTriangulator.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/_TriangulationBuilder.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/monotoneDecomposition/_RandomSegmentOrder.h"
#include "vsdk/toolkit/common/dataStructures/ArrayListStorage.h"

/**
@param originalIndices receives the index in the input polygon of each
vertex of the region
@return number of vertices of the region
*/
int MonotoneDecompositionTriangulator::stage1PrepareAndOrder(
    const _FilledRegion &region, java::ArrayList<int> &originalIndices) const {
    java::ArrayList<int> contourSizes;
    java::ArrayList<double> vertices;
    for (long i = -1; i < region.getHoles().size(); i++) {
        const java::ArrayList<_IndexedVertex> &contour =
            i < 0 ? region.getOuter() : region.getHoles().get(i);
        contourSizes.add(static_cast<int>(contour.size()));
        for (long j = 0; j < contour.size(); j++) {
            const _IndexedVertex &vertex = contour.get(j);
            originalIndices.add(vertex.originalIndex);
            vertices.add(vertex.x);
            vertices.add(vertex.y);
        }
    }

    return _SegmentTableBuilder::prepareSegments(
        ArrayListStorage::data(vertices), static_cast<int>(originalIndices.size()),
        ArrayListStorage::data(contourSizes), static_cast<int>(contourSizes.size()));
}

void MonotoneDecompositionTriangulator::stage2BootStrap(int numVertices) const {
    // [SEID1991].3 Initialize randomized incremental insertion status.
    // Stage-2 in Seidel (1991): initialize randomized insertion status.
    // Reset insertion flags and generate the randomized segment ordering used
    // by Stage-3 insertion.
    for (int i = 1; i <= numVertices; ++i) {
        _Construct::segmentAt(i).hasBeenInserted = false;
    }
    _RandomSegmentOrder::generateRandomOrdering(numVertices);
}

void MonotoneDecompositionTriangulator::stage3IncrementalBatchedInsertion(
    int numVertices) const {
    // [SEID1991].3 Execute batched randomized segment insertion into T(S).
    buildTrapezoids(numVertices);
}

void MonotoneDecompositionTriangulator::buildTrapezoids(int numVertices) const {
    _Construct::constructTrapezoids(numVertices);
}

void MonotoneDecompositionTriangulator::stage4FinalizeAndExtractTriangles(
    int numVertices, const java::ArrayList<int> &originalIndices,
    java::ArrayList<Triangle> &out) const {
    // [SEID1991].2/.3 Convert trapezoid decomposition into monotone triangles.
    java::ArrayList<Triangle> regionTriangles;
    const int nmonpoly = _Monotone::monotonateTrapezoids(numVertices);
    _Monotone::triangulateMonotonePolygons(numVertices, nmonpoly, regionTriangles);

    for (long i = 0; i < regionTriangles.size(); ++i) {
        // The Seidel decomposition numbers the vertices of the region from 1
        Triangle triangle;
        for (int j = 0; j < 3; ++j) {
            triangle.add(originalIndices.get(regionTriangles.get(i).get(j) - 1));
        }
        out.add(triangle);
    }
}

PolygonTriangulation MonotoneDecompositionTriangulator::triangulate(
    const Polygon2D &input) const {
    java::ArrayList<Triangle> triangles;
    int triangleCount = 0;
    triangulate(input, triangles, triangleCount);

    PolygonTriangulation triangulation(input);
    for (int i = 0; i < triangleCount; ++i) {
        const Triangle &triangle = triangles.get(i);
        triangulation.addTriangle(triangle.get(0), triangle.get(1),
                                  triangle.get(2));
    }
    _TriangulationBuilder::markEdges(triangulation,
                                     java::ArrayList<_ConstraintPiece>());
    return triangulation;
}

PolygonTriangulation MonotoneDecompositionTriangulator::triangulate(
    const Polygon2D &input, const TriangulationConstraints &constraints) const {
    if (constraints.isEmpty()) {
        return triangulate(input);
    }
    return _ConstrainedFaceTriangulator::triangulate(*this, input, constraints);
}

/**
Releases the trapezoids T(S) and the query structure Q(S) of the last region when
a triangulation ends, also when the contours are rejected with an exception.
*/
class TrapezoidationRelease {
  public:
    TrapezoidationRelease() = default;
    TrapezoidationRelease(const TrapezoidationRelease &) = delete;
    TrapezoidationRelease &operator=(const TrapezoidationRelease &) = delete;

    ~TrapezoidationRelease() {
        _Construct::resetTrapezoids();
        _Construct::resetTrapezoidQueryNodes();
    }
};

void MonotoneDecompositionTriangulator::triangulate(
    const Polygon2D &input, java::ArrayList<Triangle> &triangles,
    int &triangleCount) const {
    java::ArrayList<_FilledRegion> regions;
    _FilledRegionFinder::find(input, regions);
    TrapezoidationRelease release;

    triangles.clear();
    for (long i = 0; i < regions.size(); i++) {
        const _FilledRegion &region = regions.get(i);
        java::ArrayList<int> originalIndices;
        const long previousCount = triangles.size();
        const int numVertices = stage1PrepareAndOrder(region, originalIndices);
        stage2BootStrap(numVertices);
        stage3IncrementalBatchedInsertion(numVertices);
        stage4FinalizeAndExtractTriangles(numVertices, originalIndices, triangles);
        if (triangles.size() - previousCount !=
            numVertices + 2 * region.getHoles().size() - 2) {
            _Construct::rejectContours();
        }
    }
    triangleCount = static_cast<int>(triangles.size());
}
