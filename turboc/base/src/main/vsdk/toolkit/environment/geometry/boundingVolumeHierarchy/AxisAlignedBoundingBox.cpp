#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/AxisAlignedBoundingBox.h"
#include "vsdk/toolkit/environment/geometry/element/GeometryBounds.h"

AxisAlignedBoundingBox AxisAlignedBoundingBox::unbounded()
{
    const double INF = 1e30;
    return AxisAlignedBoundingBox(Vector3Dd(-INF, -INF, -INF), Vector3Dd(INF, INF, INF));
}

BOOLEAN AxisAlignedBoundingBox::isUnbounded() const
{
    const double THRESHOLD = 1e29;
    return min.x() <= -THRESHOLD || max.x() >= THRESHOLD
        || min.y() <= -THRESHOLD || max.y() >= THRESHOLD
        || min.z() <= -THRESHOLD || max.z() >= THRESHOLD;
}

AxisAlignedBoundingBox AxisAlignedBoundingBox::intersection(const AxisAlignedBoundingBox &other) const
{
    return AxisAlignedBoundingBox(
        Vector3Dd(
            min.x() > other.min.x() ? min.x() : other.min.x(),
            min.y() > other.min.y() ? min.y() : other.min.y(),
            min.z() > other.min.z() ? min.z() : other.min.z()),
        Vector3Dd(
            max.x() < other.max.x() ? max.x() : other.max.x(),
            max.y() < other.max.y() ? max.y() : other.max.y(),
            max.z() < other.max.z() ? max.z() : other.max.z()));
}

AxisAlignedBoundingBox AxisAlignedBoundingBox::fromTransformedCorners(
    const Vector3Dd &lo, const Vector3Dd &hi, const Matrix4x4d *matrixRef)
{
    GeometryBounds local;
    if (!local.setFinite(lo, hi)) return unbounded();
    const GeometryBounds result = matrixRef ? local.transformed(*matrixRef) : local;
    if (result.getKind() != GeometryBounds::Kind::Finite) return unbounded();
    return AxisAlignedBoundingBox(result.getMinimum(), result.getMaximum());
}

AxisAlignedBoundingBox AxisAlignedBoundingBox::fromGeometryBounds(const GeometryBounds &bounds)
{
    if (bounds.getKind() != GeometryBounds::Kind::Finite) return unbounded();
    return AxisAlignedBoundingBox(bounds.getMinimum(), bounds.getMaximum());
}
