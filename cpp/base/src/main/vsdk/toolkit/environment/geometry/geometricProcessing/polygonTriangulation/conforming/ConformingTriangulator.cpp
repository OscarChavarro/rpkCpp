#include "ConformingTriangulator.h"

#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/conforming/_CircleTestCriterion.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/encroachedSegments/_TriangulationConformer2.h"

void ConformingTriangulator::buildMesh(const java::ArrayList<_BoundaryEdge>& boundary,
    const _InteriorConstraints& interior, _ConstrainedMesh& mesh) const
{
    insertBoundary(boundary, 0.0, mesh);
    insertInteriorConstraints(interior, 0.0, mesh);
    _TriangulationConformer2<_ConstrainedMesh, _CircleTestCriterion<_ConstrainedMesh>>(mesh).makeConforming();
    markDomain(boundary, interior, mesh);
}
