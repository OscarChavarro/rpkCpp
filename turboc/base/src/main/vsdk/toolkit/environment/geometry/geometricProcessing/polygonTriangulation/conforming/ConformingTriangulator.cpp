#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/conforming/ConformingTriangulator.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/conforming/_CircleTestCriterion.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/encroachedSegments/_TriangulationConformer2.h"

void ConformingTriangulator::buildMesh(const ArrayList<_BoundaryEdge>& boundary,
    const _InteriorConstraints& interior, _ConstrainedMesh& mesh) const
{
    insertBoundary(boundary, 0.0, mesh);
    insertInteriorConstraints(interior, 0.0, mesh);
    _CircleTestCriterion criterion;
    _TriangulationConformer2 conformer(mesh, criterion);
    conformer.makeConforming();
    markDomain(boundary, interior, mesh);
}
