#include <cstdint>

#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "java/util/HashMap.h"
#include "java/util/TreeMap.txx"
#include "java/util/TreeSet.txx"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/TriangulationConstraints.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/_ConstraintArrangement.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/_TriangulationBuilder.h"

const double _TriangulationBuilder::PIECE_TOLERANCE = 1.0e-12;

// Bounding-volume hierarchy over the pieces. Its boxes conservatively contain
// every point accepted by isOnPiece, including its endpoint tolerance.
class TriangulationPieceIndex {
  private:
    struct Node {
        double minX, maxX, minY, maxY;
        long begin, end;
        int left, right;
    };
    const java::ArrayList<_ConstraintPiece>& pieces;
    long* order;
    Node* nodes;
    int count;

    double center(long index, bool x) const {
        const _ConstraintPiece& p = pieces.get(index);
        return x ? p.getStart().x / 2 + p.getEnd().x / 2 : p.getStart().y / 2 + p.getEnd().y / 2;
    }

    int build(long begin, long end) {
        int index = count++;
        Node& node = nodes[index];
        node.begin = begin;
        node.end = end;
        node.left = node.right = -1;
        for (long i = begin; i < end; ++i) {
            const _ConstraintPiece& p = pieces.get(order[i]);
            const Vector2Dd& a = p.getStart();
            const Vector2Dd& b = p.getEnd();
            const double dx = b.x - a.x;
            const double dy = b.y - a.y;
            const double length = java::Math::sqrt(dx * dx + dy * dy);
            const double magnitude = java::Math::max(java::Math::max(java::Math::abs(a.x), java::Math::abs(a.y)),
                java::Math::max(java::Math::abs(b.x), java::Math::abs(b.y)));
            const double margin = 2.0e-12 * (length + magnitude);
            const double minX = java::Math::min(a.x, b.x) - margin;
            const double maxX = java::Math::max(a.x, b.x) + margin;
            const double minY = java::Math::min(a.y, b.y) - margin;
            const double maxY = java::Math::max(a.y, b.y) + margin;
            if (i == begin) {
                node.minX = minX; node.maxX = maxX; node.minY = minY; node.maxY = maxY;
            }
            else {
                node.minX = java::Math::min(node.minX, minX); node.maxX = java::Math::max(node.maxX, maxX);
                node.minY = java::Math::min(node.minY, minY); node.maxY = java::Math::max(node.maxY, maxY);
            }
        }
        if (end - begin > 8) {
            const bool x = node.maxX - node.minX >= node.maxY - node.minY;
            const long middle = begin + (end - begin) / 2;
            long low = begin, high = end - 1;
            while (low < high) {
                const double pivot = center(order[low + (high - low) / 2], x);
                long i = low, j = high;
                while (i <= j) {
                    while (center(order[i], x) < pivot) ++i;
                    while (center(order[j], x) > pivot) --j;
                    if (i <= j) {
                        long tmp = order[i]; order[i++] = order[j]; order[j--] = tmp;
                    }
                }
                if (middle <= j) high = j;
                else if (middle >= i) low = i;
                else break;
            }
            node.left = build(begin, middle);
            node.right = build(middle, end);
        }
        return index;
    }

  public:
    explicit TriangulationPieceIndex(const java::ArrayList<_ConstraintPiece>& values)
        : pieces(values), order(new long[values.size()]), nodes(new Node[2 * values.size() + 1]), count(0) {
        for (long i = 0; i < values.size(); ++i) order[i] = i;
        if (values.size()) build(0, values.size());
    }
    ~TriangulationPieceIndex() { delete[] order; delete[] nodes; }
    bool empty() const { return count == 0; }
    bool contains(int index, const Vector2Dd& p) const {
        const Node& n = nodes[index];
        return p.x >= n.minX && p.x <= n.maxX && p.y >= n.minY && p.y <= n.maxY;
    }
    int left(int index) const { return nodes[index].left; }
    int right(int index) const { return nodes[index].right; }
    long begin(int index) const { return nodes[index].begin; }
    long end(int index) const { return nodes[index].end; }
    long piece(long index) const { return order[index]; }
};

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
    java::HashMap<int64_t, int> edges;
    for (long triangle = 0; triangle < triangulation.getTriangleCount(); ++triangle) {
        for (int corner = 0; corner < 3; ++corner) {
            edges.put(static_cast<int64_t>(triangulation.getTriangleVertexIndex(triangle, corner)) * vertexCount +
                triangulation.getTriangleVertexIndex(triangle, (corner + 1) % 3), 1);
        }
    }
    TriangulationPieceIndex pieceIndex(pieces);
    for (long triangle = 0; triangle < triangulation.getTriangleCount(); ++triangle) {
        for (int corner = 0; corner < 3; ++corner) {
            const int start = triangulation.getTriangleVertexIndex(triangle, corner);
            const int end = triangulation.getTriangleVertexIndex(triangle, (corner + 1) % 3);
            triangulation.setTriangleEdgeOnBoundary(triangle, corner,
                !edges.containsKey(static_cast<int64_t>(end) * vertexCount + start));
            int segment = -1;
            const bool isCandidate = (candidateEdges.get(triangle) & (1 << corner)) != 0;
            java::ArrayList<int> pending;
            if (isCandidate && !pieceIndex.empty()) pending.add(0);
            while (pending.size() > 0) {
                const int node = pending.get(pending.size() - 1);
                pending.remove(pending.size() - 1);
                if (!pieceIndex.contains(node, triangulation.getVertex(start)) ||
                    !pieceIndex.contains(node, triangulation.getVertex(end))) continue;
                if (pieceIndex.left(node) >= 0) {
                    pending.add(pieceIndex.left(node));
                    pending.add(pieceIndex.right(node));
                    continue;
                }
                for (long i = pieceIndex.begin(node); i < pieceIndex.end(node); ++i) {
                    const _ConstraintPiece& piece = pieces.get(pieceIndex.piece(i));
                    if ((segment < 0 || piece.getSegment() < segment) &&
                            isOnPiece(triangulation.getVertex(start), piece) &&
                            isOnPiece(triangulation.getVertex(end), piece)) {
                        segment = piece.getSegment();
                    }
                }
            }
            triangulation.setTriangleEdgeSegment(triangle, corner, segment);
        }
    }
}
