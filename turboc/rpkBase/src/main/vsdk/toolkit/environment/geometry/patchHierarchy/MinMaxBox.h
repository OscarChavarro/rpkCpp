#ifndef __MIN_MAX_BOX__
#define __MIN_MAX_BOX__

#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/AxisAlignedBoundingBox.h"

#include "vsdk/toolkit/environment/geometry/elements/Numeric.h"

/**
Ray clipping box of the legacy voxel grid: the slab test is VITRAL's
AxisAlignedBoundingBox::clipRaySegment, with Numeric::EPSILON as tolerance
*/
class MinMaxBox {
  private:
    AxisAlignedBoundingBox boundingBox;

  public:
    inline explicit MinMaxBox(const AxisAlignedBoundingBox *sourceBoundingBox);
    inline ~MinMaxBox();

    void updateFromBoundingBox(const AxisAlignedBoundingBox *sourceBoundingBox);
    inline bool intersect(const Ray *ray, double minimumDistance, double *maximumDistance) const;
    inline bool intersectingSegment(const Ray *ray, double *tMin, double *tMax) const;
};

MinMaxBox::MinMaxBox(const AxisAlignedBoundingBox *sourceBoundingBox):
        boundingBox(AxisAlignedBoundingBox::empty())
{
    if ( sourceBoundingBox != NULL ) {
        boundingBox = *sourceBoundingBox;
    }
}

MinMaxBox::~MinMaxBox() {
}

inline bool
MinMaxBox::intersectingSegment(const Ray *ray, double *tMin, double *tMax) const {
    if ( ray == NULL ) {
        return false;
    }
    return boundingBox.clipRaySegment(*ray, tMin, tMax, Numeric::EPSILON) ? true : false;
}

inline bool
MinMaxBox::intersect(const Ray *ray, double minimumDistance, double *maximumDistance) const {
    if ( maximumDistance == NULL ) {
        return false;
    }

    double tMin = minimumDistance;
    double tMax = *maximumDistance;
    const bool hit = intersectingSegment(ray, &tMin, &tMax);
    if ( hit ) {
        if ( tMin == minimumDistance ) {
            if ( tMax < *maximumDistance ) {
                *maximumDistance = tMax;
            }
        } else {
            if ( tMin < *maximumDistance ) {
                *maximumDistance = tMin;
            }
        }
    }
    return hit;
}

#endif
