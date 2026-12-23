#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/delaunay/DelaunayTriangulator.h"

void DelaunayTriangulator::buildMesh(const ArrayList<_BoundaryEdge>& boundary,
    const _InteriorConstraints& interior, _ConstrainedMesh& mesh) const
{
    insertBoundary(boundary, 0.0, mesh);
    insertInteriorConstraints(interior, 0.0, mesh);
    markDomain(boundary, interior, mesh);
}
