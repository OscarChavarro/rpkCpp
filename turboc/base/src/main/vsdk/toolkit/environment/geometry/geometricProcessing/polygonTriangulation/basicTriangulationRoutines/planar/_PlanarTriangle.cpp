#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/planar/_PlanarTriangle.h"

_PlanarTriangle::_PlanarTriangle(const Vector2Dd& p, const Vector2Dd& q, const Vector2Dd& r)
{
    corners[0] = p;
    corners[1] = q;
    corners[2] = r;
}

BOOLEAN _PlanarTriangle::equals(const _PlanarTriangle& other) const
{
    for (int i = 0; i < 3; ++i) {
        if (corners[0].equals(other.corners[i])) {
            return corners[1].equals(other.corners[(i + 1) % 3]) &&
                corners[2].equals(other.corners[(i + 2) % 3]);
        }
    }
    return FALSE;
}
