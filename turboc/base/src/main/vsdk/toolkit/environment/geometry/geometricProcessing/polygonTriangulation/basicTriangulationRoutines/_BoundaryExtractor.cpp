#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/surface/polygon/Polygon2D.h"
#include "vsdk/toolkit/environment/geometry/surface/polygon/_Polygon2DContour.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/_BoundaryExtractor.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/constrainedDelaunay/_ConstrainedTriangulationPlus2.h"

// Keeps, for every edge, the number of contour edges that overlap on it.
typedef _ConstrainedTriangulationPlus2 Arrangement;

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
            const _Triangulation2::VertexHandle nextRef = handles.get((j + 1) % handles.size());
            if (handles.get(j) != nextRef) {
                arrangement.insertConstraint(handles.get(j), nextRef);
            }
        }
    }
}

// An edge covered by an even number of contour edges does not separate the
// interior from the exterior.
static BOOLEAN isBoundary(const Arrangement& arrangement, const _Triangulation2::Edge& edge)
{
    if (!arrangement.isConstrained(edge)) {
        return FALSE;
    }
    /// ARENA: vertex of the `_CompactContainer` of the triangulation; valid until it is erased.
    const _Triangulation2::VertexHandle aRef = edge.getFirst()->vertex(_TriangulationCwCcw2::ccw(edge.getSecond()));
    /// ARENA: vertex of the `_CompactContainer` of the triangulation; valid until it is erased.
    const _Triangulation2::VertexHandle bRef = edge.getFirst()->vertex(_TriangulationCwCcw2::cw(edge.getSecond()));
    return arrangement.numberOfEnclosingConstraints(aRef, bRef) % 2 == 1;
}

ArrayList<_BoundaryEdge> _BoundaryExtractor::extract(const Polygon2D& polygon)
{
    ArrayList<_BoundaryEdge> boundary;
    Arrangement arrangement;
    insertContours(polygon, arrangement);
    if (arrangement.dimension() < 2) {
        return boundary;
    }
    _Triangulation2::FiniteEdges edges = arrangement.finiteEdges();
    _Triangulation2::FiniteEdgesIterator end = edges.end();
    for (_Triangulation2::FiniteEdgesIterator it = edges.begin(); it != end; ++it) {
        const _Triangulation2::Edge& edge = *it;
        if (isBoundary(arrangement, edge)) {
            boundary.add(_BoundaryEdge(
                edge.getFirst()->vertex(_TriangulationCwCcw2::ccw(edge.getSecond()))->point(),
                edge.getFirst()->vertex(_TriangulationCwCcw2::cw(edge.getSecond()))->point()));
        }
    }
    return boundary;
}
