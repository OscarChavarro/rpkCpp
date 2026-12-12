#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/surface/polygon/Polygon2D.h"
#include "vsdk/toolkit/environment/geometry/surface/polygon/_Polygon2DContour.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/TriangulationConstraints.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/_ConstraintArrangement.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/constrainedDelaunay/_ConstrainedTriangulationPlus2.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/constrainedDelaunay/_MarkDomainInTriangulation.h"

// Keeps, for every edge, the number of contour edges that overlap on it, and the lowest segment.
typedef _ConstrainedTriangulationPlus2<_ConstrainedMesh> Arrangement;

namespace {

// An edge covered by an odd number of contour edges separates the interior from the exterior.
class OddCoverBorder {
private:
    const Arrangement& arrangement;

public:
    explicit OddCoverBorder(const Arrangement& arrangement) : arrangement(arrangement) {}

    bool isBorder(const Arrangement::Edge& edge) const
    {
        if (!arrangement.isConstrained(edge)) {
            return false;
        }
        const Arrangement::VertexHandle a = edge.first->vertex(Arrangement::ccw(edge.second));
        const Arrangement::VertexHandle b = edge.first->vertex(Arrangement::cw(edge.second));
        return arrangement.numberOfEnclosingConstraints(a, b) % 2 == 1;
    }

    int segmentOf(const Arrangement::Edge& edge) const
    {
        if (!arrangement.isConstrained(edge)) {
            return -1;
        }
        const Arrangement::VertexHandle a = edge.first->vertex(Arrangement::ccw(edge.second));
        const Arrangement::VertexHandle b = edge.first->vertex(Arrangement::cw(edge.second));
        return arrangement.lowestEnclosingSegment(a, b);
    }

    // Borders and segments divide the interior in faces.
    bool isSeparator(const Arrangement::Edge& edge) const
    {
        return isBorder(edge) || segmentOf(edge) >= 0;
    }
};

}

static void insertContours(const Polygon2D& polygon, Arrangement& arrangement)
{
    for (long i = 0; i < polygon.loops.size(); ++i) {
        const java::ArrayList<Vertex2D>& loop = polygon.loops.get(i)->vertices;
        java::ArrayList<Arrangement::VertexHandle> handles;
        for (long j = 0; j < loop.size(); ++j) {
            handles.add(arrangement.insert(Vector2Dd(loop.get(j).x, loop.get(j).y)));
        }
        for (long j = 0; j < handles.size(); ++j) {
            const Arrangement::VertexHandle next = handles.get((j + 1) % handles.size());
            if (handles.get(j) != next) {
                arrangement.insertConstraint(handles.get(j), next);
            }
        }
    }
}

// Every vertex of a face in the domain is in the interior or on the boundary.
static void markVerticesInDomain(const Arrangement& arrangement,
    _HandleMap<Arrangement::VertexHandle, bool>& inDomain)
{
    for (const Arrangement::FaceHandle face : arrangement.finiteFaceHandles()) {
        if (face->isInDomain()) {
            for (int i = 0; i < 3; ++i) {
                inDomain.get(face->vertex(i)) = true;
            }
        }
    }
}

_ConstraintArrangement::_ConstraintArrangement(const Polygon2D& polygon,
    const TriangulationConstraints& constraints)
    : boundary()
    , pieces()
    , interiorEdges()
    , interiorPoints()
    , segmentVerticesInDomain()
    , pointsInDomain()
    , loopVertices()
    , loopEnds()
    , faceEnds()
{
    Arrangement arrangement;
    insertContours(polygon, arrangement);
    java::ArrayList<Arrangement::VertexHandle> segmentVertices;
    for (int i = 0; i < constraints.getSegmentCount(); ++i) {
        const Arrangement::VertexHandle start = arrangement.insert(constraints.getSegmentStart(i));
        const Arrangement::VertexHandle end = arrangement.insert(constraints.getSegmentEnd(i));
        arrangement.insertSegmentConstraint(start, end, i);
        segmentVertices.add(start);
        segmentVertices.add(end);
    }
    java::ArrayList<Arrangement::VertexHandle> pointVertices;
    for (int i = 0; i < constraints.getPointCount(); ++i) {
        pointVertices.add(arrangement.insert(constraints.getPoint(i)));
    }

    const OddCoverBorder borders(arrangement);
    if (arrangement.dimension() == 2) {
        markDomainInTriangulation(arrangement, borders);
    }
    else {
        for (const Arrangement::FaceHandle face : arrangement.allFaceHandles()) {
            face->setInDomain(false);
        }
    }

    _HandleMap<Arrangement::VertexHandle, bool> verticesInDomain(false);
    markVerticesInDomain(arrangement, verticesInDomain);
    for (long i = 0; i < segmentVertices.size(); ++i) {
        segmentVerticesInDomain.add(verticesInDomain.get(segmentVertices.get(i)));
    }
    // A segment of zero length is a point
    for (long i = 0; i < segmentVertices.size(); i += 2) {
        if (segmentVertices.get(i) == segmentVertices.get(i + 1) && verticesInDomain.get(segmentVertices.get(i))) {
            interiorPoints.add(segmentVertices.get(i)->point());
        }
    }
    for (long i = 0; i < pointVertices.size(); ++i) {
        const bool isInDomain = verticesInDomain.get(pointVertices.get(i));
        pointsInDomain.add(isInDomain);
        if (isInDomain) {
            interiorPoints.add(pointVertices.get(i)->point());
        }
    }
    if (arrangement.dimension() < 2) {
        return;
    }

    for (const Arrangement::Edge& edge : arrangement.finiteEdges()) {
        const Vector2Dd& a = edge.first->vertex(Arrangement::ccw(edge.second))->point();
        const Vector2Dd& b = edge.first->vertex(Arrangement::cw(edge.second))->point();
        const bool isBorder = borders.isBorder(edge);
        if (isBorder) {
            boundary.add(_BoundaryEdge{a, b});
        }
        const int segment = borders.segmentOf(edge);
        const Arrangement::FaceHandle neighbor = edge.first->neighbor(edge.second);
        if (segment >= 0 && (edge.first->isInDomain() || neighbor->isInDomain())) {
            pieces.add(_ConstraintPiece(a, b, segment, isBorder));
            if (!isBorder) {
                interiorEdges.add(_BoundaryEdge{a, b});
            }
        }
    }

    // Faces: the regions of the domain that the separators enclose
    _HandleMap<Arrangement::FaceHandle, int> regions(-1);
    java::ArrayList<Arrangement::FaceHandle> regionFaces;
    java::ArrayList<int> regionEnds;
    for (const Arrangement::FaceHandle start : arrangement.finiteFaceHandles()) {
        if (!start->isInDomain() || regions.get(start) >= 0) {
            continue;
        }
        const int region = static_cast<int>(regionEnds.size());
        regions.get(start) = region;
        java::ArrayList<Arrangement::FaceHandle> pending;
        pending.add(start);
        while (!pending.isEmpty()) {
            const Arrangement::FaceHandle face = pending.get(pending.size() - 1);
            pending.remove(pending.size() - 1);
            regionFaces.add(face);
            for (int i = 0; i < 3; ++i) {
                const Arrangement::FaceHandle neighbor = face->neighbor(i);
                if (!borders.isSeparator(Arrangement::Edge(face, i)) && regions.get(neighbor) < 0) {
                    regions.get(neighbor) = region;
                    pending.add(neighbor);
                }
            }
        }
        regionEnds.add(static_cast<int>(regionFaces.size()));
    }

    // The loops of a region follow the separators that have another region at their right.
    // At each vertex, the next separator is the first one found turning clockwise.
    _HandleMap<Arrangement::FaceHandle, int> visitedEdges(0);
    long first = 0;
    for (long region = 0; region < regionEnds.size(); ++region) {
        for (long k = first; k < regionEnds.get(region); ++k) {
            const Arrangement::FaceHandle face = regionFaces.get(k);
            for (int i = 0; i < 3; ++i) {
                const bool isLoopEdge = borders.isSeparator(Arrangement::Edge(face, i)) &&
                    regions.get(face->neighbor(i)) != region;
                if (!isLoopEdge || (visitedEdges.get(face) & (1 << i)) != 0) {
                    continue;
                }
                Arrangement::FaceHandle current = face;
                int edgeIndex = i;
                do {
                    visitedEdges.get(current) |= 1 << edgeIndex;
                    loopVertices.add(current->vertex(Arrangement::ccw(edgeIndex))->point());
                    const Arrangement::VertexHandle vertex = current->vertex(Arrangement::cw(edgeIndex));
                    int vertexIndex = current->index(vertex);
                    while (true) {
                        const int next = Arrangement::cw(vertexIndex);
                        if (borders.isSeparator(Arrangement::Edge(current, next)) &&
                                regions.get(current->neighbor(next)) != region) {
                            edgeIndex = next;
                            break;
                        }
                        current = current->neighbor(next);
                        vertexIndex = current->index(vertex);
                    }
                } while (current != face || edgeIndex != i);
                loopEnds.add(static_cast<int>(loopVertices.size()));
            }
        }
        faceEnds.add(static_cast<int>(loopEnds.size()));
        first = regionEnds.get(region);
    }
}

const java::ArrayList<_BoundaryEdge>&
_ConstraintArrangement::getBoundary() const
{
    return boundary;
}

const java::ArrayList<_ConstraintPiece>&
_ConstraintArrangement::getPieces() const
{
    return pieces;
}

_InteriorConstraints
_ConstraintArrangement::getInteriorConstraints() const
{
    return _InteriorConstraints(interiorEdges, interiorPoints);
}

bool
_ConstraintArrangement::isSegmentVertexInDomain(int segmentIndex, int end) const
{
    return segmentVerticesInDomain.get(2 * segmentIndex + end);
}

bool
_ConstraintArrangement::isPointInDomain(int pointIndex) const
{
    return pointsInDomain.get(pointIndex);
}

long
_ConstraintArrangement::getFaceCount() const
{
    return faceEnds.size();
}

void
_ConstraintArrangement::buildFacePolygon(long faceIndex, Polygon2D& polygon) const
{
    const int firstLoop = faceIndex == 0 ? 0 : faceEnds.get(faceIndex - 1);
    for (int loop = firstLoop; loop < faceEnds.get(faceIndex); ++loop) {
        if (loop > firstLoop) {
            polygon.nextLoop();
        }
        const int firstVertex = loop == 0 ? 0 : loopEnds.get(loop - 1);
        for (int i = firstVertex; i < loopEnds.get(loop); ++i) {
            polygon.addVertex(loopVertices.get(i).x, loopVertices.get(i).y);
        }
    }
}
