#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/surface/polygon/Polygon2D.h"
#include "vsdk/toolkit/environment/geometry/surface/polygon/_Polygon2DContour.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/_BoundaryExtractor.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/constrainedDelaunay/_ConstrainedTriangulationPlus2.h"

// Keeps, for every edge, the number of contour edges that overlap on it.
typedef _ConstrainedTriangulationPlus2<_ConstrainedMesh> Arrangement;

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

// An edge covered by an even number of contour edges does not separate the
// interior from the exterior.
static bool isBoundary(const Arrangement& arrangement, const Arrangement::Edge& edge)
{
    if (!arrangement.isConstrained(edge)) {
        return false;
    }
    const Arrangement::VertexHandle a = edge.first->vertex(Arrangement::ccw(edge.second));
    const Arrangement::VertexHandle b = edge.first->vertex(Arrangement::cw(edge.second));
    return arrangement.numberOfEnclosingConstraints(a, b) % 2 == 1;
}

java::ArrayList<_BoundaryEdge> _BoundaryExtractor::extract(const Polygon2D& polygon)
{
    java::ArrayList<_BoundaryEdge> boundary;
    Arrangement arrangement;
    insertContours(polygon, arrangement);
    if (arrangement.dimension() < 2) {
        return boundary;
    }
    for (const Arrangement::Edge& edge : arrangement.finiteEdges()) {
        if (isBoundary(arrangement, edge)) {
            boundary.add(_BoundaryEdge{
                edge.first->vertex(Arrangement::ccw(edge.second))->point(),
                edge.first->vertex(Arrangement::cw(edge.second))->point()});
        }
    }
    return boundary;
}
