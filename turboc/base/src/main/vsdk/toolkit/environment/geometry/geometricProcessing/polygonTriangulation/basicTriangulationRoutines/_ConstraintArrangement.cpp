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
        /// ARENA: vertex of the `_CompactContainer` of the triangulation; valid until it is erased.
        const Arrangement::VertexHandle aRef = edge.getFirst()->vertex(_TriangulationCwCcw2::ccw(edge.getSecond()));
        /// ARENA: vertex of the `_CompactContainer` of the triangulation; valid until it is erased.
        const Arrangement::VertexHandle bRef = edge.getFirst()->vertex(_TriangulationCwCcw2::cw(edge.getSecond()));
        return arrangement.numberOfEnclosingConstraints(aRef, bRef) % 2 == 1;
    }

    int segmentOf(const _Triangulation2::Edge& edge) const
    {
        if (!arrangement.isConstrained(edge)) {
            return -1;
        }
        /// ARENA: vertex of the `_CompactContainer` of the triangulation; valid until it is erased.
        const Arrangement::VertexHandle aRef = edge.getFirst()->vertex(_TriangulationCwCcw2::ccw(edge.getSecond()));
        /// ARENA: vertex of the `_CompactContainer` of the triangulation; valid until it is erased.
        const Arrangement::VertexHandle bRef = edge.getFirst()->vertex(_TriangulationCwCcw2::cw(edge.getSecond()));
        return arrangement.lowestEnclosingSegment(aRef, bRef);
    }

    // Borders and segments divide the interior in faces.
    BOOLEAN isSeparator(const _Triangulation2::Edge& edge) const
    {
        return isBorder(edge) || segmentOf(edge) >= 0;
    }
};

static void insertContours(const Polygon2D& polygon, Arrangement& arrangement)
{
    for (long i = 0; i < polygon.getLoops().size(); ++i) {
        const ArrayList<Vertex2D>& loop = polygon.getLoops().get(i)->getVertices();
        ArrayList<_DelaunayMeshVertexBase2*> handles;
        long j;
        for (j = 0; j < loop.size(); ++j) {
            handles.add(arrangement.insert(Vector2Dd(loop.get(j).getX(), loop.get(j).getY())));
        }
        for (j = 0; j < handles.size(); ++j) {
            /// ARENA: vertex of the `_CompactContainer` of the triangulation; valid until it is
            /// erased.
            const Arrangement::VertexHandle nextRef = handles.get((j + 1) % handles.size());
            if (handles.get(j) != nextRef) {
                arrangement.insertConstraint(handles.get(j), nextRef);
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
        /// ARENA: face of the `_CompactContainer` of the triangulation; valid until it is erased.
        const Arrangement::FaceHandle faceRef = *it;
        if (faceRef->isInDomain()) {
            for (int i = 0; i < 3; ++i) {
                inDomain.get(faceRef->vertex(i)) = TRUE;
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
        /// ARENA: vertex of the `_CompactContainer` of the triangulation; valid until it is erased.
        const Arrangement::VertexHandle startRef = arrangement.insert(constraints.getSegmentStart(i));
        /// ARENA: vertex of the `_CompactContainer` of the triangulation; valid until it is erased.
        const Arrangement::VertexHandle endRef = arrangement.insert(constraints.getSegmentEnd(i));
        arrangement.insertSegmentConstraint(startRef, endRef, i);
        segmentVertices.add(startRef);
        segmentVertices.add(endRef);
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
            /// ARENA: face of the `_CompactContainer` of the triangulation; valid until it is
            /// erased.
            const Arrangement::FaceHandle faceRef = *all;
            faceRef->setInDomain(FALSE);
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
        const Vector2Dd& a = edge.getFirst()->vertex(_TriangulationCwCcw2::ccw(edge.getSecond()))->point();
        const Vector2Dd& b = edge.getFirst()->vertex(_TriangulationCwCcw2::cw(edge.getSecond()))->point();
        const BOOLEAN isBorder = borders.isBorder(edge);
        if (isBorder) {
            boundary.add(_BoundaryEdge(a, b));
        }
        const int segment = borders.segmentOf(edge);
        /// ARENA: face of the `_CompactContainer` of the triangulation; valid until it is erased.
        const Arrangement::FaceHandle neighborRef = edge.getFirst()->neighbor(edge.getSecond());
        if (segment >= 0 && (edge.getFirst()->isInDomain() || neighborRef->isInDomain())) {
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
        /// ARENA: face of the `_CompactContainer` of the triangulation; valid until it is erased.
        const Arrangement::FaceHandle startRef = *faceIterator;
        if (!startRef->isInDomain() || regions.get(startRef) >= 0) {
            continue;
        }
        const int region = (int)regionEnds.size();
        regions.get(startRef) = region;
        ArrayList<_DelaunayMeshFaceBase2*> pending;
        pending.add(startRef);
        while (!pending.isEmpty()) {
            /// ARENA: face of the `_CompactContainer` of the triangulation; valid until it is
            /// erased.
            const Arrangement::FaceHandle faceRef = pending.get(pending.size() - 1);
            pending.remove(pending.size() - 1);
            regionFaces.add(faceRef);
            for (int index = 0; index < 3; ++index) {
                /// ARENA: face of the `_CompactContainer` of the triangulation; valid until it is
                /// erased.
                const Arrangement::FaceHandle neighborRef = faceRef->neighbor(index);
                if (!borders.isSeparator(_Triangulation2::Edge(faceRef, index)) && regions.get(neighborRef) < 0) {
                    regions.get(neighborRef) = region;
                    pending.add(neighborRef);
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
            /// ARENA: face of the `_CompactContainer` of the triangulation; valid until it is
            /// erased.
            const Arrangement::FaceHandle faceRef = regionFaces.get(k);
            for (int index = 0; index < 3; ++index) {
                const BOOLEAN isLoopEdge = borders.isSeparator(_Triangulation2::Edge(faceRef, index)) &&
                    regions.get(faceRef->neighbor(index)) != region;
                if (!isLoopEdge || (visitedEdges.get(faceRef) & (1 << index)) != 0) {
                    continue;
                }
                /// ARENA: face of the `_CompactContainer` of the triangulation; valid until it is
                /// erased.
                Arrangement::FaceHandle currentRef = faceRef;
                int edgeIndex = index;
                do {
                    visitedEdges.get(currentRef) |= 1 << edgeIndex;
                    loopVertices.add(currentRef->vertex(_TriangulationCwCcw2::ccw(edgeIndex))->point());
                    /// ARENA: vertex of the `_CompactContainer` of the triangulation; valid until
                    /// it is erased.
                    const Arrangement::VertexHandle vertexRef = currentRef->vertex(_TriangulationCwCcw2::cw(edgeIndex));
                    int vertexIndex = currentRef->index(vertexRef);
                    for (;;) {
                        const int next = _TriangulationCwCcw2::cw(vertexIndex);
                        if (borders.isSeparator(_Triangulation2::Edge(currentRef, next)) &&
                                regions.get(currentRef->neighbor(next)) != region) {
                            edgeIndex = next;
                            break;
                        }
                        currentRef = currentRef->neighbor(next);
                        vertexIndex = currentRef->index(vertexRef);
                    }
                } while (currentRef != faceRef || edgeIndex != index);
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
            polygon.addVertex(loopVertices.get(i).x(), loopVertices.get(i).y());
        }
    }
}
