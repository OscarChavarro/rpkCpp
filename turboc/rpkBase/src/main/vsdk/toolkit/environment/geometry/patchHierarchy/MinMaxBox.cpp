#include "vsdk/toolkit/environment/geometry/patchHierarchy/MinMaxBox.h"

void
MinMaxBox::updateFromBoundingBox(const AxisAlignedBoundingBox *sourceBoundingBox) {
    if ( sourceBoundingBox == NULL ) {
        return;
    }
    boundingBox = *sourceBoundingBox;
}
