#include "java/util/ArrayList.txx"
#include "java/util/TreeMap.txx"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/_BoundaryExtractor.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/_ConstrainedMeshTriangulator.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/_PlanarPointKey.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/_ConstraintArrangement.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/_TriangulationBuilder.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/TriangulationConstraints.h"

PolygonTriangulation _ConstrainedMeshTriangulator::exportInterior(const Polygon2D& polygon,
    const _ConstrainedMesh& mesh)
{
    PolygonTriangulation result(polygon);
    // Vertices with the same position share the index of the first one.
    java::TreeMap<_PlanarPointKey, int> indices;
    for (long i = 0; i < result.getVertexCount(); ++i) {
        const Vector2Dd& vertex = result.getVertex(i);
        indices.putIfAbsent(_PlanarPointKey{vertex.x, vertex.y}, static_cast<int>(i));
    }

    for (const _ConstrainedMesh::FaceHandle face : mesh.finiteFaceHandles()) {
        if (!face->isInDomain()) {
            continue;
        }
        int triangle[3];
        for (int i = 0; i < 3; ++i) {
            const Vector2Dd& point = face->vertex(i)->point();
            const int nextIndex = static_cast<int>(result.getVertexCount());
            triangle[i] = indices.putIfAbsent(_PlanarPointKey{point.x, point.y}, nextIndex);
            if (triangle[i] == nextIndex) {
                result.addVertex(point);
            }
        }
        result.addTriangle(triangle[0], triangle[1], triangle[2]);
    }
    return result;
}

PolygonTriangulation _ConstrainedMeshTriangulator::triangulate(const Polygon2D& polygon) const
{
    const java::ArrayList<_BoundaryEdge> boundary = _BoundaryExtractor::extract(polygon);
    _ConstrainedMesh mesh;
    if (!boundary.isEmpty()) {
        buildMesh(boundary, _InteriorConstraints(), mesh);
    }
    PolygonTriangulation result = exportInterior(polygon, mesh);
    _TriangulationBuilder::markEdges(result, java::ArrayList<_ConstraintPiece>());
    return result;
}

PolygonTriangulation _ConstrainedMeshTriangulator::triangulate(const Polygon2D& polygon,
    const TriangulationConstraints& constraints) const
{
    if (constraints.isEmpty()) {
        return triangulate(polygon);
    }
    const _ConstraintArrangement arrangement(polygon, constraints);
    _ConstrainedMesh mesh;
    if (!arrangement.getBoundary().isEmpty()) {
        buildMesh(arrangement.getBoundary(), arrangement.getInteriorConstraints(), mesh);
    }
    _TriangulationBuilder builder(polygon, constraints, arrangement);
    for (const _ConstrainedMesh::FaceHandle face : mesh.finiteFaceHandles()) {
        if (face->isInDomain()) {
            // The edge from the corner i is the one in front of the corner i + 2
            int constrainedEdges = 0;
            for (int i = 0; i < 3; ++i) {
                if (face->isConstrained((i + 2) % 3)) {
                    constrainedEdges |= 1 << i;
                }
            }
            builder.addTriangle(face->vertex(0)->point(), face->vertex(1)->point(), face->vertex(2)->point(),
                constrainedEdges);
        }
    }
    return builder.build(arrangement.getPieces());
}
