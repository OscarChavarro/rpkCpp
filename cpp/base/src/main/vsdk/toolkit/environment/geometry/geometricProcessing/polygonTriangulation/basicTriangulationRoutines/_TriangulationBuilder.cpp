#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "java/util/TreeMap.txx"
#include "java/util/TreeSet.txx"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/TriangulationConstraints.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/_ConstraintArrangement.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/_TriangulationBuilder.h"

const double _TriangulationBuilder::PIECE_TOLERANCE = 1.0e-12;

_TriangulationBuilder::_TriangulationBuilder(const Polygon2D& polygon,
    const TriangulationConstraints& constraints, const _ConstraintArrangement& arrangement)
    : result(polygon)
    , indices()
    , candidateEdges()
{
    for (long i = 0; i < result.getVertexCount(); ++i) {
        const Vector2Dd& vertex = result.getVertex(i);
        indices.putIfAbsent(_PlanarPointKey{vertex.x, vertex.y}, static_cast<int>(i));
    }
    const long firstConstraintVertex = result.getVertexCount();
    result.setConstraintCounts(constraints.getSegmentCount(), constraints.getPointCount());
    for (int i = 0; i < constraints.getSegmentCount(); ++i) {
        for (int end = 0; end < 2; ++end) {
            if (arrangement.isSegmentVertexInDomain(i, end)) {
                result.setSegmentVertexIndex(i, end, indexOf(constraints.getSegmentVertex(i, end)));
            }
        }
    }
    for (int i = 0; i < constraints.getPointCount(); ++i) {
        if (arrangement.isPointInDomain(i)) {
            result.setPointVertexIndex(i, indexOf(constraints.getPoint(i)));
        }
    }
    result.setConstraintVertexCount(result.getVertexCount() - firstConstraintVertex);
}

int
_TriangulationBuilder::indexOf(const Vector2Dd& position)
{
    const int nextIndex = static_cast<int>(result.getVertexCount());
    const int index = indices.putIfAbsent(_PlanarPointKey{position.x, position.y}, nextIndex);
    if (index == nextIndex) {
        result.addVertex(position);
    }
    return index;
}

void
_TriangulationBuilder::addTriangle(const Vector2Dd& a, const Vector2Dd& b, const Vector2Dd& c)
{
    addTriangle(a, b, c, 7);
}

void
_TriangulationBuilder::addTriangle(const Vector2Dd& a, const Vector2Dd& b, const Vector2Dd& c,
    int candidateEdgeMask)
{
    const int indexA = indexOf(a);
    const int indexB = indexOf(b);
    const int indexC = indexOf(c);
    result.addTriangle(indexA, indexB, indexC);
    candidateEdges.add(candidateEdgeMask);
}

PolygonTriangulation
_TriangulationBuilder::build(const java::ArrayList<_ConstraintPiece>& pieces)
{
    markEdges(result, pieces, candidateEdges);
    return result;
}

bool
_TriangulationBuilder::isOnPiece(const Vector2Dd& point, const _ConstraintPiece& piece)
{
    const Vector2Dd& start = piece.getStart();
    const Vector2Dd& end = piece.getEnd();
    if (point == start || point == end) {
        return true;
    }
    const double dx = end.x - start.x;
    const double dy = end.y - start.y;
    const double length = java::Math::sqrt(dx * dx + dy * dy);
    if (length == 0.0) {
        return false;
    }
    const double magnitude = java::Math::max(
        java::Math::max(java::Math::abs(start.x), java::Math::abs(start.y)),
        java::Math::max(java::Math::abs(end.x), java::Math::abs(end.y)));
    const double tolerance = PIECE_TOLERANCE * (length + magnitude);
    const double px = point.x - start.x;
    const double py = point.y - start.y;
    const double along = (px * dx + py * dy) / length;
    const double across = (dx * py - dy * px) / length;
    return java::Math::abs(across) <= tolerance && along >= -tolerance && along <= length + tolerance;
}

void
_TriangulationBuilder::markEdges(PolygonTriangulation& triangulation,
    const java::ArrayList<_ConstraintPiece>& pieces)
{
    java::ArrayList<int> candidateEdges;
    for (long triangle = 0; triangle < triangulation.getTriangleCount(); ++triangle) {
        candidateEdges.add(7);
    }
    markEdges(triangulation, pieces, candidateEdges);
}

void
_TriangulationBuilder::markEdges(PolygonTriangulation& triangulation,
    const java::ArrayList<_ConstraintPiece>& pieces, const java::ArrayList<int>& candidateEdges)
{
    // Directed edges, as start * vertexCount + end
    const long vertexCount = triangulation.getVertexCount();
    java::TreeSet<long> edges;
    for (long triangle = 0; triangle < triangulation.getTriangleCount(); ++triangle) {
        for (int corner = 0; corner < 3; ++corner) {
            edges.add(triangulation.getTriangleVertexIndex(triangle, corner) * vertexCount +
                triangulation.getTriangleVertexIndex(triangle, (corner + 1) % 3));
        }
    }
    for (long triangle = 0; triangle < triangulation.getTriangleCount(); ++triangle) {
        for (int corner = 0; corner < 3; ++corner) {
            const int start = triangulation.getTriangleVertexIndex(triangle, corner);
            const int end = triangulation.getTriangleVertexIndex(triangle, (corner + 1) % 3);
            triangulation.setTriangleEdgeOnBoundary(triangle, corner,
                !edges.contains(end * vertexCount + start));
            int segment = -1;
            const bool isCandidate = (candidateEdges.get(triangle) & (1 << corner)) != 0;
            for (long i = 0; isCandidate && i < pieces.size(); ++i) {
                const _ConstraintPiece& piece = pieces.get(i);
                if ((segment < 0 || piece.getSegment() < segment) &&
                        isOnPiece(triangulation.getVertex(start), piece) &&
                        isOnPiece(triangulation.getVertex(end), piece)) {
                    segment = piece.getSegment();
                }
            }
            triangulation.setTriangleEdgeSegment(triangle, corner, segment);
        }
    }
}
