#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/surface/polygon/Polygon2D.h"
#include "vsdk/toolkit/environment/geometry/surface/polygon/_Polygon2DContour.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/TriangulationConstraints.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/_ConstraintArrangement.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/constrainedDelaunay/_ConstrainedTriangulationPlus2.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/constrainedDelaunay/_MarkDomainInTriangulation.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/triangulationDataStructure/_HandleMap.h"

// Keeps, for every edge, the number of contour edges that overlap on it, and the lowest segment.
typedef _ConstrainedTriangulationPlus2 Arrangement;

// An edge covered by an odd number of contour edges separates the interior from the exterior.
//
// C++ port note: the anonymous namespace of the cpp port is not available.
class OddCoverBorder : public _ConstrainedEdgeBorder {
private:
    const Arrangement& arrangement;

public:
    explicit OddCoverBorder(const Arrangement& mesh) : _ConstrainedEdgeBorder(mesh), arrangement(mesh) {}

    virtual BOOLEAN isBorder(const _Triangulation2::Edge& edge) const
    {
        if (!arrangement.isConstrained(edge)) {
            return FALSE;
        }
        const Arrangement::VertexHandle a = edge.first->vertex(_TriangulationCwCcw2::ccw(edge.second));
        const Arrangement::VertexHandle b = edge.first->vertex(_TriangulationCwCcw2::cw(edge.second));
        return arrangement.numberOfEnclosingConstraints(a, b) % 2 == 1;
    }

    int segmentOf(const _Triangulation2::Edge& edge) const
    {
        if (!arrangement.isConstrained(edge)) {
            return -1;
        }
        const Arrangement::VertexHandle a = edge.first->vertex(_TriangulationCwCcw2::ccw(edge.second));
        const Arrangement::VertexHandle b = edge.first->vertex(_TriangulationCwCcw2::cw(edge.second));
        return arrangement.lowestEnclosingSegment(a, b);
    }

    // Borders and segments divide the interior in faces.
    BOOLEAN isSeparator(const _Triangulation2::Edge& edge) const
    {
        return isBorder(edge) || segmentOf(edge) >= 0;
    }
};

static void insertContours(const Polygon2D& polygon, Arrangement& arrangement)
{
    for (long i = 0; i < polygon.loops.size(); ++i) {
        const ArrayList<Vertex2D>& loop = polygon.loops.get(i)->vertices;
        ArrayList<_DelaunayMeshVertexBase2*> handles;
        long j;
        for (j = 0; j < loop.size(); ++j) {
            handles.add(arrangement.insert(Vector2Dd(loop.get(j).x, loop.get(j).y)));
        }
        for (j = 0; j < handles.size(); ++j) {
            const Arrangement::VertexHandle next = handles.get((j + 1) % handles.size());
            if (handles.get(j) != next) {
                arrangement.insertConstraint(handles.get(j), next);
            }
        }
    }
}

// Every vertex of a face in the domain is in the interior or on the boundary.
static void markVerticesInDomain(const Arrangement& arrangement,
    _HandleMap<_DelaunayMeshVertexBase2*, BOOLEAN>& inDomain)
{
    const _Triangulation2::FiniteFaceHandles faces = arrangement.finiteFaceHandles();
    const _Triangulation2::FiniteFaceHandleIterator end = faces.end();
    for (_Triangulation2::FiniteFaceHandleIterator it = faces.begin(); it != end; ++it) {
        const Arrangement::FaceHandle face = *it;
        if (face->isInDomain()) {
            for (int i = 0; i < 3; ++i) {
                inDomain.get(face->vertex(i)) = TRUE;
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
    ArrayList<_DelaunayMeshVertexBase2*> segmentVertices;
    int i;
    for (i = 0; i < constraints.getSegmentCount(); ++i) {
        const Arrangement::VertexHandle start = arrangement.insert(constraints.getSegmentStart(i));
        const Arrangement::VertexHandle end = arrangement.insert(constraints.getSegmentEnd(i));
        arrangement.insertSegmentConstraint(start, end, i);
        segmentVertices.add(start);
        segmentVertices.add(end);
    }
    ArrayList<_DelaunayMeshVertexBase2*> pointVertices;
    for (i = 0; i < constraints.getPointCount(); ++i) {
        pointVertices.add(arrangement.insert(constraints.getPoint(i)));
    }

    const OddCoverBorder borders(arrangement);
    if (arrangement.dimension() == 2) {
        markDomainInTriangulation(arrangement, borders);
    }
    else {
        const _Triangulation2::AllFaceHandles allFaces = arrangement.allFaceHandles();
        const _Triangulation2::AllFaceHandleIterator allEnd = allFaces.end();
        for (_Triangulation2::AllFaceHandleIterator all = allFaces.begin(); all != allEnd; ++all) {
            const Arrangement::FaceHandle face = *all;
            face->setInDomain(FALSE);
        }
    }

    _HandleMap<_DelaunayMeshVertexBase2*, BOOLEAN> verticesInDomain(FALSE);
    markVerticesInDomain(arrangement, verticesInDomain);
    long k;
    for (k = 0; k < segmentVertices.size(); ++k) {
        segmentVerticesInDomain.add(verticesInDomain.get(segmentVertices.get(k)));
    }
    // A segment of zero length is a point
    for (k = 0; k < segmentVertices.size(); k += 2) {
        if (segmentVertices.get(k) == segmentVertices.get(k + 1) && verticesInDomain.get(segmentVertices.get(k))) {
            interiorPoints.add(segmentVertices.get(k)->point());
        }
    }
    for (k = 0; k < pointVertices.size(); ++k) {
        const BOOLEAN isInDomain = verticesInDomain.get(pointVertices.get(k));
        pointsInDomain.add(isInDomain);
        if (isInDomain) {
            interiorPoints.add(pointVertices.get(k)->point());
        }
    }
    if (arrangement.dimension() < 2) {
        return;
    }

    const _Triangulation2::FiniteEdges edges = arrangement.finiteEdges();
    const _Triangulation2::FiniteEdgesIterator edgesEnd = edges.end();
    for (_Triangulation2::FiniteEdgesIterator edgeIterator = edges.begin(); edgeIterator != edgesEnd;
            ++edgeIterator) {
        const _Triangulation2::Edge& edge = *edgeIterator;
        const Vector2Dd& a = edge.first->vertex(_TriangulationCwCcw2::ccw(edge.second))->point();
        const Vector2Dd& b = edge.first->vertex(_TriangulationCwCcw2::cw(edge.second))->point();
        const BOOLEAN isBorder = borders.isBorder(edge);
        if (isBorder) {
            boundary.add(_BoundaryEdge(a, b));
        }
        const int segment = borders.segmentOf(edge);
        const Arrangement::FaceHandle neighbor = edge.first->neighbor(edge.second);
        if (segment >= 0 && (edge.first->isInDomain() || neighbor->isInDomain())) {
            pieces.add(_ConstraintPiece(a, b, segment, isBorder));
            if (!isBorder) {
                interiorEdges.add(_BoundaryEdge(a, b));
            }
        }
    }

    // Faces: the regions of the domain that the separators enclose
    _HandleMap<_DelaunayMeshFaceBase2*, int> regions(-1);
    ArrayList<_DelaunayMeshFaceBase2*> regionFaces;
    ArrayList<int> regionEnds;
    const _Triangulation2::FiniteFaceHandles faces = arrangement.finiteFaceHandles();
    const _Triangulation2::FiniteFaceHandleIterator facesEnd = faces.end();
    for (_Triangulation2::FiniteFaceHandleIterator faceIterator = faces.begin(); faceIterator != facesEnd;
            ++faceIterator) {
        const Arrangement::FaceHandle start = *faceIterator;
        if (!start->isInDomain() || regions.get(start) >= 0) {
            continue;
        }
        const int region = (int)regionEnds.size();
        regions.get(start) = region;
        ArrayList<_DelaunayMeshFaceBase2*> pending;
        pending.add(start);
        while (!pending.isEmpty()) {
            const Arrangement::FaceHandle face = pending.get(pending.size() - 1);
            pending.remove(pending.size() - 1);
            regionFaces.add(face);
            for (int index = 0; index < 3; ++index) {
                const Arrangement::FaceHandle neighbor = face->neighbor(index);
                if (!borders.isSeparator(_Triangulation2::Edge(face, index)) && regions.get(neighbor) < 0) {
                    regions.get(neighbor) = region;
                    pending.add(neighbor);
                }
            }
        }
        regionEnds.add((int)regionFaces.size());
    }

    // The loops of a region follow the separators that have another region at their right.
    // At each vertex, the next separator is the first one found turning clockwise.
    _HandleMap<_DelaunayMeshFaceBase2*, int> visitedEdges(0);
    long first = 0;
    for (long region = 0; region < regionEnds.size(); ++region) {
        for (k = first; k < regionEnds.get(region); ++k) {
            const Arrangement::FaceHandle face = regionFaces.get(k);
            for (int index = 0; index < 3; ++index) {
                const BOOLEAN isLoopEdge = borders.isSeparator(_Triangulation2::Edge(face, index)) &&
                    regions.get(face->neighbor(index)) != region;
                if (!isLoopEdge || (visitedEdges.get(face) & (1 << index)) != 0) {
                    continue;
                }
                Arrangement::FaceHandle current = face;
                int edgeIndex = index;
                do {
                    visitedEdges.get(current) |= 1 << edgeIndex;
                    loopVertices.add(current->vertex(_TriangulationCwCcw2::ccw(edgeIndex))->point());
                    const Arrangement::VertexHandle vertex = current->vertex(_TriangulationCwCcw2::cw(edgeIndex));
                    int vertexIndex = current->index(vertex);
                    for (;;) {
                        const int next = _TriangulationCwCcw2::cw(vertexIndex);
                        if (borders.isSeparator(_Triangulation2::Edge(current, next)) &&
                                regions.get(current->neighbor(next)) != region) {
                            edgeIndex = next;
                            break;
                        }
                        current = current->neighbor(next);
                        vertexIndex = current->index(vertex);
                    }
                } while (current != face || edgeIndex != index);
                loopEnds.add((int)loopVertices.size());
            }
        }
        faceEnds.add((int)loopEnds.size());
        first = regionEnds.get(region);
    }
}

const ArrayList<_BoundaryEdge>&
_ConstraintArrangement::getBoundary() const
{
    return boundary;
}

const ArrayList<_ConstraintPiece>&
_ConstraintArrangement::getPieces() const
{
    return pieces;
}

_InteriorConstraints
_ConstraintArrangement::getInteriorConstraints() const
{
    return _InteriorConstraints(interiorEdges, interiorPoints);
}

BOOLEAN
_ConstraintArrangement::isSegmentVertexInDomain(int segmentIndex, int end) const
{
    return segmentVerticesInDomain.get(2 * segmentIndex + end);
}

BOOLEAN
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
