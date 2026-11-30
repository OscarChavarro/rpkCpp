#ifndef __RPK_AXIS_ALIGNED_BOUNDING_BOX__
#define __RPK_AXIS_ALIGNED_BOUNDING_BOX__

#include "java/lang/Double.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"

/**
Axis aligned box `[min, max]`. Its interface follows VITRAL's
AxisAlignedBoundingBox (see doc/aabbPlan.md), which is meant to replace it:
the box is a value, and the operations that grow it return a new box.
*/
class RpkAxisAlignedBoundingBox {
  private:
    Vector3Dd min;
    Vector3Dd max;

    static bool inline
    clipAxisSlab(
        double minimumBound,
        double maximumBound,
        double origin,
        double direction,
        double toleranceScale,
        double *nearDistance,
        double *farDistance);

  public:
    /**
    The box [(0, 0, 0), (0, 0, 0)], as VITRAL's default; use empty() for a
    box to be grown
    */
    RpkAxisAlignedBoundingBox();
    RpkAxisAlignedBoundingBox(const Vector3Dd &min, const Vector3Dd &max);

    /**
    The box that contains nothing: enclosing it with another box, or
    expanding it by a point, gives that box or that point
    */
    static RpkAxisAlignedBoundingBox empty();

    const Vector3Dd &getMin() const;
    const Vector3Dd &getMax() const;

    RpkAxisAlignedBoundingBox enclosing(const RpkAxisAlignedBoundingBox &other) const;
    RpkAxisAlignedBoundingBox expandedBy(const Vector3Dd &point) const;
    Vector3Dd centroid() const;
    double extent(int axis) const;
    bool containsPointWithTolerance(const Vector3Dd &point, double tolerance) const;

    double maxExtent() const;
    bool disjointToOtherBoundingBox(const RpkAxisAlignedBoundingBox &other) const;
    bool behindPlane(const Vector3Dd &normal, double distance) const;
    void enlargeTinyBit(double epsilon);
    void corners(Vector3Dd out[8]) const;
    bool intersectingSegment(const Ray &ray, double *tMin, double *tMax, double epsilon) const;
};

inline
RpkAxisAlignedBoundingBox::RpkAxisAlignedBoundingBox(const Vector3Dd &min, const Vector3Dd &max):
    min(min), max(max)
{
}

inline RpkAxisAlignedBoundingBox
RpkAxisAlignedBoundingBox::empty() {
    return RpkAxisAlignedBoundingBox(
        Vector3Dd(java::Double::MAX_VALUE, java::Double::MAX_VALUE, java::Double::MAX_VALUE),
        Vector3Dd(-java::Double::MAX_VALUE, -java::Double::MAX_VALUE, -java::Double::MAX_VALUE));
}

inline const Vector3Dd &
RpkAxisAlignedBoundingBox::getMin() const {
    return min;
}

inline const Vector3Dd &
RpkAxisAlignedBoundingBox::getMax() const {
    return max;
}

inline RpkAxisAlignedBoundingBox
RpkAxisAlignedBoundingBox::enclosing(const RpkAxisAlignedBoundingBox &other) const {
    return RpkAxisAlignedBoundingBox(
        Vector3Dd(
            min.x() < other.min.x() ? min.x() : other.min.x(),
            min.y() < other.min.y() ? min.y() : other.min.y(),
            min.z() < other.min.z() ? min.z() : other.min.z()),
        Vector3Dd(
            max.x() > other.max.x() ? max.x() : other.max.x(),
            max.y() > other.max.y() ? max.y() : other.max.y(),
            max.z() > other.max.z() ? max.z() : other.max.z()));
}

inline RpkAxisAlignedBoundingBox
RpkAxisAlignedBoundingBox::expandedBy(const Vector3Dd &point) const {
    return RpkAxisAlignedBoundingBox(
        Vector3Dd(
            min.x() < point.x() ? min.x() : point.x(),
            min.y() < point.y() ? min.y() : point.y(),
            min.z() < point.z() ? min.z() : point.z()),
        Vector3Dd(
            max.x() > point.x() ? max.x() : point.x(),
            max.y() > point.y() ? max.y() : point.y(),
            max.z() > point.z() ? max.z() : point.z()));
}

inline Vector3Dd
RpkAxisAlignedBoundingBox::centroid() const {
    return Vector3Dd(
        (min.x() + max.x()) * 0.5,
        (min.y() + max.y()) * 0.5,
        (min.z() + max.z()) * 0.5);
}

inline double
RpkAxisAlignedBoundingBox::extent(int axis) const {
    if ( axis == 0 ) {
        return max.x() - min.x();
    }
    if ( axis == 1 ) {
        return max.y() - min.y();
    }
    return max.z() - min.z();
}

inline bool
RpkAxisAlignedBoundingBox::containsPointWithTolerance(const Vector3Dd &point, double tolerance) const {
    return
        point.x() >= min.x() - tolerance &&
        point.x() <= max.x() + tolerance &&
        point.y() >= min.y() - tolerance &&
        point.y() <= max.y() + tolerance &&
        point.z() >= min.z() - tolerance &&
        point.z() <= max.z() + tolerance;
}

inline bool
RpkAxisAlignedBoundingBox::clipAxisSlab(
    double minimumBound,
    double maximumBound,
    double origin,
    double direction,
    double toleranceScale,
    double *nearDistance,
    double *farDistance) {
    if ( direction == 0.0 ) {
        return !(origin < minimumBound || origin > maximumBound);
    }

    const double invDirection = 1.0 / direction;
    double entryDistance = (minimumBound - origin) * invDirection;
    double exitDistance = (maximumBound - origin) * invDirection;
    if ( entryDistance > exitDistance ) {
        const double swapValue = entryDistance;
        entryDistance = exitDistance;
        exitDistance = swapValue;
    }

    if ( exitDistance < *nearDistance ) {
        return false;
    }
    if ( entryDistance > *nearDistance ) {
        *nearDistance = entryDistance;
    }
    if ( exitDistance < *farDistance ) {
        *farDistance = exitDistance;
    }
    return *nearDistance <= (*farDistance * toleranceScale);
}

/**
Clips the ray parameter interval [*tMin, *tMax] against the box, with the
far end scaled by (1 + epsilon) as tolerance. On return, *tMin and *tMax hold
the clipped interval
*/
inline bool
RpkAxisAlignedBoundingBox::intersectingSegment(const Ray &ray, double *tMin, double *tMax, double epsilon) const {
    if ( tMin == nullptr || tMax == nullptr ) {
        return false;
    }

    const double minimumDistance = *tMin;
    const double maximumDistance = *tMax;
    double nearDistance = minimumDistance;
    double farDistance = maximumDistance;
    const double toleranceScale = 1.0 + epsilon;

    if ( !clipAxisSlab(
            min.x(), max.x(),
            ray.getOrigin().x(), ray.getDirection().x(),
            toleranceScale,
            &nearDistance, &farDistance) ) {
        return false;
    }
    if ( !clipAxisSlab(
            min.y(), max.y(),
            ray.getOrigin().y(), ray.getDirection().y(),
            toleranceScale,
            &nearDistance, &farDistance) ) {
        return false;
    }
    if ( !clipAxisSlab(
            min.z(), max.z(),
            ray.getOrigin().z(), ray.getDirection().z(),
            toleranceScale,
            &nearDistance, &farDistance) ) {
        return false;
    }

    *tMin = nearDistance;
    *tMax = farDistance;

    if ( nearDistance == minimumDistance ) {
        if ( farDistance < maximumDistance ) {
            return true;
        }
    } else {
        if ( nearDistance < maximumDistance ) {
            return true;
        }
    }
    return false;
}

inline double
RpkAxisAlignedBoundingBox::maxExtent() const {
    const double dx = max.x() - min.x();
    const double dy = max.y() - min.y();
    const double dz = max.z() - min.z();
    return dx > dy
           ? (dx > dz ? dx : dz)
           : (dy > dz ? dy : dz);
}

/**
True if the two given bounding boxes are disjoint
*/
inline bool
RpkAxisAlignedBoundingBox::disjointToOtherBoundingBox(const RpkAxisAlignedBoundingBox &other) const {
    return
            (min.x() > other.max.x()) || (other.min.x() > max.x()) ||
            (min.y() > other.max.y()) || (other.min.y() > max.y()) ||
            (min.z() > other.max.z()) || (other.min.z() > max.z());
}

inline void
RpkAxisAlignedBoundingBox::corners(Vector3Dd out[8]) const {
    const double minX = min.x();
    const double minY = min.y();
    const double minZ = min.z();
    const double maxX = max.x();
    const double maxY = max.y();
    const double maxZ = max.z();

    out[0] = Vector3Dd(minX, minY, minZ);
    out[1] = Vector3Dd(maxX, minY, minZ);
    out[2] = Vector3Dd(minX, maxY, minZ);
    out[3] = Vector3Dd(maxX, maxY, minZ);
    out[4] = Vector3Dd(minX, minY, maxZ);
    out[5] = Vector3Dd(maxX, minY, maxZ);
    out[6] = Vector3Dd(minX, maxY, maxZ);
    out[7] = Vector3Dd(maxX, maxY, maxZ);
}

#endif
