#include "java/lang/Math.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/delaunayRefinement/RefinedTriangulator.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/delaunayRefinement/_DelaunayMeshSizeCriteria2.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/delaunayRefinement/_DelaunayTerminator.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/constrainedDelaunay/_MarkDomainInTriangulation.h"

const double RefinedTriangulator::MINIMUM_ANGLE_BOUND = 0.125;

const double RefinedTriangulator::EDGE_LENGTH_TOLERANCE = 1.4;

RefinedTriangulator::RefinedTriangulator(double desiredEdgeLength, int triangleCount)
    : edgeLength(desiredEdgeLength)
    , targetTriangleCount(triangleCount)
{
}

double RefinedTriangulator::chooseEdgeLength(const ArrayList<_BoundaryEdge>& boundary) const
{
    if (edgeLength > 0.0) {
        return edgeLength;
    }
    _ConstrainedMesh mesh;
    insertBoundary(boundary, 0.0, mesh);
    markDomainInTriangulation(mesh);
    const double triangleArea = interiorArea(mesh) / targetTriangleCount;
    return Math::sqrt(4.0 * triangleArea / Math::sqrt(3.0));
}

void RefinedTriangulator::buildMesh(const ArrayList<_BoundaryEdge>& boundary,
    const _InteriorConstraints& interior, _ConstrainedMesh& mesh) const
{
    const double desiredEdgeLength = chooseEdgeLength(boundary);
    insertBoundary(boundary, desiredEdgeLength, mesh);
    insertInteriorConstraints(interior, desiredEdgeLength, mesh);
    markDomain(boundary, interior, mesh);
    refineDelaunayMesh(mesh, _DelaunayMeshSizeCriteria2(MINIMUM_ANGLE_BOUND, EDGE_LENGTH_TOLERANCE * desiredEdgeLength));
}
