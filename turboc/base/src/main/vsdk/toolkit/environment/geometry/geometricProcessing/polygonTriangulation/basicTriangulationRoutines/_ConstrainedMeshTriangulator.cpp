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
    TreeMap<_PlanarPointKey, int> indices;
    for (long i = 0; i < result.getVertexCount(); ++i) {
        const Vector2Dd& vertex = result.getVertex(i);
        indices.putIfAbsent(_PlanarPointKey(vertex.x(), vertex.y()), (int)i);
    }

    _Triangulation2::FiniteFaceHandles faces = mesh.finiteFaceHandles();
    _Triangulation2::FiniteFaceHandleIterator end = faces.end();
    for (_Triangulation2::FiniteFaceHandleIterator it = faces.begin(); it != end; ++it) {
        /// ARENA: face of the `_CompactContainer` of the triangulation; valid until it is erased.
        const _ConstrainedMesh::FaceHandle faceRef = *it;
        if (!faceRef->isInDomain()) {
            continue;
        }
        int triangle[3];
        for (int j = 0; j < 3; ++j) {
            const Vector2Dd& point = faceRef->vertex(j)->point();
            const int nextIndex = (int)result.getVertexCount();
            triangle[j] = indices.putIfAbsent(_PlanarPointKey(point.x(), point.y()), nextIndex);
            if (triangle[j] == nextIndex) {
                result.addVertex(point);
            }
        }
        result.addTriangle(triangle[0], triangle[1], triangle[2]);
    }
    return result;
}

PolygonTriangulation _ConstrainedMeshTriangulator::triangulate(const Polygon2D& polygon) const
{
    const ArrayList<_BoundaryEdge> boundary(_BoundaryExtractor::extract(polygon));
    _ConstrainedMesh mesh;
    if (!boundary.isEmpty()) {
        buildMesh(boundary, _InteriorConstraints(), mesh);
    }
    PolygonTriangulation result = exportInterior(polygon, mesh);
    _TriangulationBuilder::markEdges(result, ArrayList<_ConstraintPiece>());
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
    _Triangulation2::FiniteFaceHandles faces = mesh.finiteFaceHandles();
    _Triangulation2::FiniteFaceHandleIterator end = faces.end();
    for (_Triangulation2::FiniteFaceHandleIterator it = faces.begin(); it != end; ++it) {
        /// ARENA: face of the `_CompactContainer` of the triangulation; valid until it is erased.
        const _ConstrainedMesh::FaceHandle faceRef = *it;
        if (faceRef->isInDomain()) {
            // The edge from the corner i is the one in front of the corner i + 2
            int constrainedEdges = 0;
            for (int i = 0; i < 3; ++i) {
                if (faceRef->isConstrained((i + 2) % 3)) {
                    constrainedEdges |= 1 << i;
                }
            }
            builder.addTriangle(faceRef->vertex(0)->point(), faceRef->vertex(1)->point(), faceRef->vertex(2)->point(),
                constrainedEdges);
        }
    }
    return builder.build(arrangement.getPieces());
}
