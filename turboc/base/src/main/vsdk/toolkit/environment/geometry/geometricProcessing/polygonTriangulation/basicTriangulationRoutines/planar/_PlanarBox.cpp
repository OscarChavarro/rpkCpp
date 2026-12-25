#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/Double.h"
#include "java/lang/Math.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/planar/_PlanarBox.h"

_PlanarBox::_PlanarBox(const Vector2Dd& point)
    : xMin(point.x()), yMin(point.y()), xMax(point.x()), yMax(point.y())
{
}

double _PlanarBox::advance(double value, int steps)
{
    const double direction = steps > 0 ?
        Double::POSITIVE_INFINITY : Double::NEGATIVE_INFINITY;
    for (int i = steps < 0 ? -steps : steps; i > 0; --i) {
        value = Math::nextAfter(value, direction);
    }
    return value;
}

void _PlanarBox::include(const Vector2Dd& point)
{
    xMin = Math::min(xMin, point.x());
    yMin = Math::min(yMin, point.y());
    xMax = Math::max(xMax, point.x());
    yMax = Math::max(yMax, point.y());
}

void _PlanarBox::dilate(int steps)
{
    xMin = advance(xMin, -steps);
    yMin = advance(yMin, -steps);
    xMax = advance(xMax, steps);
    yMax = advance(yMax, steps);
}

BOOLEAN _PlanarBox::contains(const Vector2Dd& point) const
{
    return xMin <= point.x() && point.x() <= xMax && yMin <= point.y() && point.y() <= yMax;
}

BOOLEAN _PlanarBox::isWithin(int steps) const
{
    return xMax <= advance(xMin, steps) && yMax <= advance(yMin, steps);
}
