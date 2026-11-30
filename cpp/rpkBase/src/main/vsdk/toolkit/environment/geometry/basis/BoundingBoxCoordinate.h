#ifndef __BOUNDING_BOX_COORDINATE__
#define __BOUNDING_BOX_COORDINATE__

#include "vsdk/toolkit/environment/geometry/basis/BoundingBoxCoordinateIndex.h"
#include "vsdk/toolkit/environment/geometry/basis/RpkAxisAlignedBoundingBox.h"

/**
Access to the six coordinates of a bounding box through the indices of
BoundingBoxCoordinateIndex: MIN_X, MIN_Y and MIN_Z select the components of
the minimum corner, MAX_X, MAX_Y and MAX_Z those of the maximum corner. This
indexing belongs to RenderPark (shaft planes, binary model format), so it is
kept out of the box class
*/
class BoundingBoxCoordinate {
  public:
    static inline double
    valueAt(const RpkAxisAlignedBoundingBox &box, int index) {
        return index < MAX_X ? box.getMin().component(index) : box.getMax().component(index - MAX_X);
    }
};

#endif
