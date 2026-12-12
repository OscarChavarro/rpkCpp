#include "java/lang/Math.h"
#include "RefinedTriangulator.h"

#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/delaunayRefinement/_DelaunayMeshSizeCriteria2.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/delaunayRefinement/_DelaunayTerminator.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/constrainedDelaunay/_MarkDomainInTriangulation.h"

typedef _DelaunayMeshSizeCriteria2<_ConstrainedMesh> MeshCriteria;

RefinedTriangulator::RefinedTriangulator(double edgeLength, int targetTriangleCount)
    : edgeLength(edgeLength)
    , targetTriangleCount(targetTriangleCount)
{
}

double RefinedTriangulator::chooseEdgeLength(const java::ArrayList<_BoundaryEdge>& boundary) const
{
    if (edgeLength > 0.0) {
        return edgeLength;
    }
    _ConstrainedMesh mesh;
    insertBoundary(boundary, 0.0, mesh);
    markDomainInTriangulation(mesh);
    const double triangleArea = interiorArea(mesh) / targetTriangleCount;
    return java::Math::sqrt(4.0 * triangleArea / java::Math::sqrt(3.0));
}

void RefinedTriangulator::buildMesh(const java::ArrayList<_BoundaryEdge>& boundary,
    const _InteriorConstraints& interior, _ConstrainedMesh& mesh) const
{
    const double desiredEdgeLength = chooseEdgeLength(boundary);
    insertBoundary(boundary, desiredEdgeLength, mesh);
    insertInteriorConstraints(interior, desiredEdgeLength, mesh);
    markDomain(boundary, interior, mesh);
    refineDelaunayMesh(mesh, MeshCriteria(MINIMUM_ANGLE_BOUND, EDGE_LENGTH_TOLERANCE * desiredEdgeLength));
}
