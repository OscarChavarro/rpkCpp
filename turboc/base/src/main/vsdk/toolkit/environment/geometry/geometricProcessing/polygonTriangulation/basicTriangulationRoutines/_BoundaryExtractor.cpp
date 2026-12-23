#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/surface/polygon/Polygon2D.h"
#include "vsdk/toolkit/environment/geometry/surface/polygon/_Polygon2DContour.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/_BoundaryExtractor.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/constrainedDelaunay/_ConstrainedTriangulationPlus2.h"

// Keeps, for every edge, the number of contour edges that overlap on it.
typedef _ConstrainedTriangulationPlus2 Arrangement;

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
            const _Triangulation2::VertexHandle next = handles.get((j + 1) % handles.size());
            if (handles.get(j) != next) {
                arrangement.insertConstraint(handles.get(j), next);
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
    const _Triangulation2::VertexHandle a = edge.first->vertex(_TriangulationCwCcw2::ccw(edge.second));
    const _Triangulation2::VertexHandle b = edge.first->vertex(_TriangulationCwCcw2::cw(edge.second));
    return arrangement.numberOfEnclosingConstraints(a, b) % 2 == 1;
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
                edge.first->vertex(_TriangulationCwCcw2::ccw(edge.second))->point(),
                edge.first->vertex(_TriangulationCwCcw2::cw(edge.second))->point()));
        }
    }
    return boundary;
}
