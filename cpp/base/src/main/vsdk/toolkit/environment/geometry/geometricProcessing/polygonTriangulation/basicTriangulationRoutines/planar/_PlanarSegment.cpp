#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/planar/_PlanarSegment.h"

_PlanarSegment::_PlanarSegment(const Vector2Dd& sourcePoint, const Vector2Dd& targetPoint)
    : source(sourcePoint), target(targetPoint)
{
}

bool _PlanarSegment::equals(const _PlanarSegment& other) const
{
    return source.equals(other.source) && target.equals(other.target);
}
