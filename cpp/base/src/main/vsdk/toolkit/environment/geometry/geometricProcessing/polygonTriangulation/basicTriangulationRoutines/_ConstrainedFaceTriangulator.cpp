#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/surface/polygon/Polygon2D.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/PolygonTriangulator.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/_ConstrainedFaceTriangulator.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/_ConstraintArrangement.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/_TriangulationBuilder.h"

PolygonTriangulation
_ConstrainedFaceTriangulator::triangulate(const PolygonTriangulator& method, const Polygon2D& polygon,
    const TriangulationConstraints& constraints)
{
    const _ConstraintArrangement arrangement(polygon, constraints);
    _TriangulationBuilder builder(polygon, constraints, arrangement);
    for (long face = 0; face < arrangement.getFaceCount(); ++face) {
        Polygon2D facePolygon;
        arrangement.buildFacePolygon(face, facePolygon);
        const PolygonTriangulation part = method.triangulate(facePolygon);
        for (long triangle = 0; triangle < part.getTriangleCount(); ++triangle) {
            builder.addTriangle(part.getTriangleVertex(triangle, 0), part.getTriangleVertex(triangle, 1),
                part.getTriangleVertex(triangle, 2));
        }
    }
    return builder.build(arrangement.getPieces());
}
