#include "java/lang/Double.h"
#include "java/lang/Math.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/planar/_PlanarBox.h"

_PlanarBox::_PlanarBox(const Vector2Dd& point)
    : xMin(point.x), yMin(point.y), xMax(point.x), yMax(point.y)
{
}

double _PlanarBox::advance(double value, int steps)
{
    const double direction = steps > 0 ?
        java::Double::POSITIVE_INFINITY : java::Double::NEGATIVE_INFINITY;
    for (int i = java::Math::abs(steps); i > 0; --i) {
        value = java::Math::nextAfter(value, direction);
    }
    return value;
}

void _PlanarBox::include(const Vector2Dd& point)
{
    xMin = java::Math::min(xMin, point.x);
    yMin = java::Math::min(yMin, point.y);
    xMax = java::Math::max(xMax, point.x);
    yMax = java::Math::max(yMax, point.y);
}

void _PlanarBox::dilate(int steps)
{
    xMin = advance(xMin, -steps);
    yMin = advance(yMin, -steps);
    xMax = advance(xMax, steps);
    yMax = advance(yMax, steps);
}

bool _PlanarBox::contains(const Vector2Dd& point) const
{
    return xMin <= point.x && point.x <= xMax && yMin <= point.y && point.y <= yMax;
}

bool _PlanarBox::isWithin(int steps) const
{
    return xMax <= advance(xMin, steps) && yMax <= advance(yMin, steps);
}
