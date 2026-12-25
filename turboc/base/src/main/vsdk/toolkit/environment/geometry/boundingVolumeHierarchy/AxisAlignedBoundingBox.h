#ifndef __AXIS_ALIGNED_BOUNDING_BOX__
#define __AXIS_ALIGNED_BOUNDING_BOX__

#include "vsdk/toolkit/common/VSDK.h"

#include "vsdk/toolkit/common/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/RaySlabReciprocals.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"

class GeometryBounds;

/**
Axis aligned box `[min, max]`. Coordinates beyond `1e29` stand for an
unbounded box. The ray tests are the slab method of Kay and Kajiya (1986);
they, the point test and the operations that combine and measure boxes are
the hottest filters of a render, so their definitions are inline in this
header.
*/
class AxisAlignedBoundingBox {
  private:
    Vector3Dd min;
    Vector3Dd max;

    /// BORROW: `nearDistanceRef`, `farDistanceRef`: valid during the call; never deleted here.
    static BOOLEAN clipAxisSlab(
        double minimumBound, double maximumBound,
        double origin, double direction, double toleranceScale,
        double *nearDistanceRef, double *farDistanceRef);

  public:
    // Only used by ArrayList
    AxisAlignedBoundingBox();
    AxisAlignedBoundingBox(const Vector3Dd &min, const Vector3Dd &max);

    const Vector3Dd &getMin() const;
    const Vector3Dd &getMax() const;

    static AxisAlignedBoundingBox unbounded();
    static AxisAlignedBoundingBox empty();
    BOOLEAN isUnbounded() const;

    AxisAlignedBoundingBox enclosing(const AxisAlignedBoundingBox &other) const;
    AxisAlignedBoundingBox intersection(const AxisAlignedBoundingBox &other) const;
    AxisAlignedBoundingBox expandedBy(const Vector3Dd &point) const;
    /** Copy of the box grown on each axis by `fraction` of its extent on
    that axis, or by `minimumMargin` where that is larger. */
    AxisAlignedBoundingBox expandedByRelativeMargin(double fraction, double minimumMargin) const;
    Vector3Dd centroid() const;
    double extent(int axis) const;
    /** Largest of the three extents. */
    double maxExtent() const;
    /** The eight corners, x varying fastest, then y, then z:
    `(min.x, min.y, min.z)`, `(max.x, min.y, min.z)`, `(min.x, max.y, min.z)`,
    ..., `(max.x, max.y, max.z)`. */
    /// BORROW: `outRef`: valid during the call; never deleted here.
    void corners(Vector3Dd outRef[8]) const;
    /** True if the boxes share no point; boxes that only touch are not
    disjoint. */
    BOOLEAN isDisjointFrom(const AxisAlignedBoundingBox &other) const;
    /** True if the whole box lies on the back side of the plane
    `normal . p + distance = 0` (touching it counts as behind): the test of
    the corner farthest along `normal`, after F. Tampieri, "Fast Vertex
    Radiosity Update", Graphics Gems II, p 303. */
    BOOLEAN isBehindPlane(const Vector3Dd &normal, double distance) const;

    /** World box around the eight corners of `[lo, hi]` transformed by
    `matrixRef` (column vectors, as `GeometryBounds::transformed`); without a
    matrix, the box `[lo, hi]` itself. */
    /// BORROW: `matrixRef`: valid during the call; never deleted here.
    static AxisAlignedBoundingBox fromTransformedCorners(
        const Vector3Dd &lo, const Vector3Dd &hi, const Matrix4x4d *matrixRef);
    /** Box of finite geometry bounds; any other kind (empty, unbounded,
    indeterminate, unsupported) gives the unbounded box, which is always
    conservative. */
    static AxisAlignedBoundingBox fromGeometryBounds(const GeometryBounds &bounds);

    /** Slab test for ray parameters in [0, +inf). */
    BOOLEAN intersectsRayForward(const Ray &ray) const;
    /** Slab test for ray parameters in [0, +inf), with the reciprocals of
    the ray direction computed beforehand. */
    BOOLEAN intersectsRayForward(const Ray &ray, const RaySlabReciprocals &reciprocals) const;
    /** Slab test for ray parameters in [0, maxT]. */
    BOOLEAN intersectsRayBefore(const Ray &ray, double maxT) const;
    /** `intersectsRayBefore` for a row of a table of boxes (minimum x, y, z
    and maximum x, y, z), with the reciprocals of the ray direction computed
    beforehand. */
    /// BORROW: `boxRef`: valid during the call; never deleted here.
    static BOOLEAN intersectsRayBefore(const double *boxRef, const Vector3Dd &origin,
        const RaySlabReciprocals &reciprocals, double maxT);
    /** Clips the ray parameter interval `[*tMin, *tMax]` against the box,
    with the far end of each slab scaled by `1 + epsilon` as tolerance; a
    direction component that is exactly zero tests the origin coordinate
    against its slab instead. When the ray crosses all three slabs, `*tMin`
    and `*tMax` receive the clipped interval, and the result is true if that
    interval starts at the given `*tMin` and ends before the given `*tMax`,
    or starts after the given `*tMin` and before the given `*tMax`. Otherwise
    the result is false; a box that contains the whole interval gives false
    too, so callers use it for a segment whose start lies outside the box. */
    /// BORROW: `tMinRef`, `tMaxRef`: valid during the call; never deleted here.
    BOOLEAN clipRaySegment(const Ray &ray, double *tMinRef, double *tMaxRef, double epsilon) const;

    BOOLEAN containsPointWithTolerance(const Vector3Dd &point, double tolerance) const;
};

// C++ port note: the lambdas of the cpp version, as functions of the slab
// interval [tMin,tMax] that they update
inline BOOLEAN aabbUpdateSlabAxis(double originCoord, double invDir, BOOLEAN degenerate,
    double minCoord, double maxCoord, double& tMin, double& tMax)
{
    if (degenerate) {
        return originCoord >= minCoord && originCoord <= maxCoord;
    }
    double nearT = (minCoord - originCoord) * invDir;
    double farT = (maxCoord - originCoord) * invDir;
    if (nearT > farT) {
        const double tmp = nearT;
        nearT = farT;
        farT = tmp;
    }
    tMin = nearT > tMin ? nearT : tMin;
    tMax = farT < tMax ? farT : tMax;
    return tMin <= tMax;
}

inline BOOLEAN aabbUpdateDirectionAxis(double originCoord, double directionCoord,
    double minCoord, double maxCoord, double& tMin, double& tMax)
{
    if (directionCoord > -1e-12 && directionCoord < 1e-12) {
        return originCoord >= minCoord && originCoord <= maxCoord;
    }
    const double invDir = 1.0 / directionCoord;
    double nearT = (minCoord - originCoord) * invDir;
    double farT = (maxCoord - originCoord) * invDir;
    if (nearT > farT) {
        const double tmp = nearT;
        nearT = farT;
        farT = tmp;
    }
    tMin = nearT > tMin ? nearT : tMin;
    tMax = farT < tMax ? farT : tMax;
    return tMin <= tMax;
}

inline AxisAlignedBoundingBox::AxisAlignedBoundingBox() : min(0.0, 0.0, 0.0), max(0.0, 0.0, 0.0)
{
}

inline AxisAlignedBoundingBox::AxisAlignedBoundingBox(const Vector3Dd &min, const Vector3Dd &max) :
    min(min), max(max)
{
}

inline AxisAlignedBoundingBox AxisAlignedBoundingBox::empty()
{
    const double INF = 1e30;
    return AxisAlignedBoundingBox(Vector3Dd(INF, INF, INF), Vector3Dd(-INF, -INF, -INF));
}

inline const Vector3Dd &AxisAlignedBoundingBox::getMin() const
{
    return min;
}

inline const Vector3Dd &AxisAlignedBoundingBox::getMax() const
{
    return max;
}

inline AxisAlignedBoundingBox AxisAlignedBoundingBox::enclosing(const AxisAlignedBoundingBox &other) const
{
    return AxisAlignedBoundingBox(
        Vector3Dd(
            min.x() < other.min.x() ? min.x() : other.min.x(),
            min.y() < other.min.y() ? min.y() : other.min.y(),
            min.z() < other.min.z() ? min.z() : other.min.z()),
        Vector3Dd(
            max.x() > other.max.x() ? max.x() : other.max.x(),
            max.y() > other.max.y() ? max.y() : other.max.y(),
            max.z() > other.max.z() ? max.z() : other.max.z()));
}

inline AxisAlignedBoundingBox AxisAlignedBoundingBox::expandedBy(const Vector3Dd &point) const
{
    return AxisAlignedBoundingBox(
        Vector3Dd(
            min.x() < point.x() ? min.x() : point.x(),
            min.y() < point.y() ? min.y() : point.y(),
            min.z() < point.z() ? min.z() : point.z()),
        Vector3Dd(
            max.x() > point.x() ? max.x() : point.x(),
            max.y() > point.y() ? max.y() : point.y(),
            max.z() > point.z() ? max.z() : point.z()));
}

inline AxisAlignedBoundingBox AxisAlignedBoundingBox::expandedByRelativeMargin(
    double fraction, double minimumMargin) const
{
    double dx = (max.x() - min.x()) * fraction;
    double dy = (max.y() - min.y()) * fraction;
    double dz = (max.z() - min.z()) * fraction;
    if (dx < minimumMargin) dx = minimumMargin;
    if (dy < minimumMargin) dy = minimumMargin;
    if (dz < minimumMargin) dz = minimumMargin;
    return AxisAlignedBoundingBox(
        Vector3Dd(min.x() - dx, min.y() - dy, min.z() - dz),
        Vector3Dd(max.x() + dx, max.y() + dy, max.z() + dz));
}

inline Vector3Dd AxisAlignedBoundingBox::centroid() const
{
    return Vector3Dd(
        (min.x() + max.x()) * 0.5,
        (min.y() + max.y()) * 0.5,
        (min.z() + max.z()) * 0.5);
}

inline double AxisAlignedBoundingBox::extent(int axis) const
{
    if (axis == 0) return max.x() - min.x();
    if (axis == 1) return max.y() - min.y();
    return max.z() - min.z();
}

inline double AxisAlignedBoundingBox::maxExtent() const
{
    const double dx = max.x() - min.x();
    const double dy = max.y() - min.y();
    const double dz = max.z() - min.z();
    return dx > dy ? (dx > dz ? dx : dz) : (dy > dz ? dy : dz);
}

inline void AxisAlignedBoundingBox::corners(Vector3Dd outRef[8]) const
{
    outRef[0] = Vector3Dd(min.x(), min.y(), min.z());
    outRef[1] = Vector3Dd(max.x(), min.y(), min.z());
    outRef[2] = Vector3Dd(min.x(), max.y(), min.z());
    outRef[3] = Vector3Dd(max.x(), max.y(), min.z());
    outRef[4] = Vector3Dd(min.x(), min.y(), max.z());
    outRef[5] = Vector3Dd(max.x(), min.y(), max.z());
    outRef[6] = Vector3Dd(min.x(), max.y(), max.z());
    outRef[7] = Vector3Dd(max.x(), max.y(), max.z());
}

inline BOOLEAN AxisAlignedBoundingBox::isDisjointFrom(const AxisAlignedBoundingBox &other) const
{
    return
        min.x() > other.max.x() || other.min.x() > max.x() ||
        min.y() > other.max.y() || other.min.y() > max.y() ||
        min.z() > other.max.z() || other.min.z() > max.z();
}

inline BOOLEAN AxisAlignedBoundingBox::isBehindPlane(const Vector3Dd &normal, double distance) const
{
    const Vector3Dd farthest(
        normal.x() > 0.0 ? max.x() : min.x(),
        normal.y() > 0.0 ? max.y() : min.y(),
        normal.z() > 0.0 ? max.z() : min.z());
    return normal.dotProduct(farthest) + distance <= 0.0;
}

inline BOOLEAN AxisAlignedBoundingBox::intersectsRayForward(const Ray &ray) const
{
    return intersectsRayForward(ray, RaySlabReciprocals(ray.getDirection()));
}

inline BOOLEAN AxisAlignedBoundingBox::intersectsRayForward(
    const Ray &ray, const RaySlabReciprocals &reciprocals) const
{
    const Vector3Dd origin = ray.getOrigin();
    double tMin = 0.0;
    double tMax = 1e30;


    return
        aabbUpdateSlabAxis(origin.x(), reciprocals.getInverseX(), reciprocals.isDegenerateX(),
                   min.x(), max.x(), tMin, tMax) &&
        aabbUpdateSlabAxis(origin.y(), reciprocals.getInverseY(), reciprocals.isDegenerateY(),
                   min.y(), max.y(), tMin, tMax) &&
        aabbUpdateSlabAxis(origin.z(), reciprocals.getInverseZ(), reciprocals.isDegenerateZ(),
                   min.z(), max.z(), tMin, tMax) &&
        tMax >= 0.0;
}

inline BOOLEAN AxisAlignedBoundingBox::intersectsRayBefore(const Ray &ray, double maxT) const
{
    const Vector3Dd origin = ray.getOrigin();
    const Vector3Dd direction = ray.getDirection();
    double tMin = 0.0;
    double tMax = maxT;


    return
        aabbUpdateDirectionAxis(origin.x(), direction.x(), min.x(), max.x(), tMin, tMax) &&
        aabbUpdateDirectionAxis(origin.y(), direction.y(), min.y(), max.y(), tMin, tMax) &&
        aabbUpdateDirectionAxis(origin.z(), direction.z(), min.z(), max.z(), tMin, tMax) &&
        tMax >= 0.0;
}

inline BOOLEAN AxisAlignedBoundingBox::intersectsRayBefore(const double *boxRef, const Vector3Dd &origin,
    const RaySlabReciprocals &reciprocals, double maxT)
{
    double tMin = 0.0;
    double tMax = maxT;

    return
        aabbUpdateSlabAxis(origin.x(), reciprocals.getInverseX(), reciprocals.isDegenerateX(),
                   boxRef[0], boxRef[3], tMin, tMax) &&
        aabbUpdateSlabAxis(origin.y(), reciprocals.getInverseY(), reciprocals.isDegenerateY(),
                   boxRef[1], boxRef[4], tMin, tMax) &&
        aabbUpdateSlabAxis(origin.z(), reciprocals.getInverseZ(), reciprocals.isDegenerateZ(),
                   boxRef[2], boxRef[5], tMin, tMax) &&
        tMax >= 0.0;
}

inline BOOLEAN AxisAlignedBoundingBox::clipAxisSlab(
    double minimumBound, double maximumBound,
    double origin, double direction, double toleranceScale,
    double *nearDistanceRef, double *farDistanceRef)
{
    if (direction == 0.0) {
        return !(origin < minimumBound || origin > maximumBound);
    }
    const double invDirection = 1.0 / direction;
    double entryDistance = (minimumBound - origin) * invDirection;
    double exitDistance = (maximumBound - origin) * invDirection;
    if (entryDistance > exitDistance) {
        const double tmp = entryDistance;
        entryDistance = exitDistance;
        exitDistance = tmp;
    }
    if (exitDistance < *nearDistanceRef) {
        return FALSE;
    }
    if (entryDistance > *nearDistanceRef) {
        *nearDistanceRef = entryDistance;
    }
    if (exitDistance < *farDistanceRef) {
        *farDistanceRef = exitDistance;
    }
    return *nearDistanceRef <= *farDistanceRef * toleranceScale;
}

inline BOOLEAN AxisAlignedBoundingBox::clipRaySegment(
    const Ray &ray, double *tMinRef, double *tMaxRef, double epsilon) const
{
    if (tMinRef == NULL || tMaxRef == NULL) {
        return FALSE;
    }
    const double minimumDistance = *tMinRef;
    const double maximumDistance = *tMaxRef;
    double nearDistance = minimumDistance;
    double farDistance = maximumDistance;
    const double toleranceScale = 1.0 + epsilon;
    const Vector3Dd &origin = ray.getOrigin();
    const Vector3Dd &direction = ray.getDirection();

    if (!clipAxisSlab(min.x(), max.x(), origin.x(), direction.x(), toleranceScale,
                      &nearDistance, &farDistance) ||
        !clipAxisSlab(min.y(), max.y(), origin.y(), direction.y(), toleranceScale,
                      &nearDistance, &farDistance) ||
        !clipAxisSlab(min.z(), max.z(), origin.z(), direction.z(), toleranceScale,
                      &nearDistance, &farDistance)) {
        return FALSE;
    }

    *tMinRef = nearDistance;
    *tMaxRef = farDistance;
    if (nearDistance == minimumDistance) {
        return farDistance < maximumDistance;
    }
    return nearDistance < maximumDistance;
}

inline BOOLEAN AxisAlignedBoundingBox::containsPointWithTolerance(const Vector3Dd &point, double tolerance) const
{
    return
        point.x() >= min.x() - tolerance &&
        point.x() <= max.x() + tolerance &&
        point.y() >= min.y() - tolerance &&
        point.y() <= max.y() + tolerance &&
        point.z() >= min.z() - tolerance &&
        point.z() <= max.z() + tolerance;
}

#endif
