#include "vsdk/toolkit/skin/MinMaxBox.h"

void
MinMaxBox::updateFromBoundingBox(const AxisAlignedBoundingBox *sourceBoundingBox) {
    if ( sourceBoundingBox == NULL ) {
        return;
    }
    boundingBox = *sourceBoundingBox;
}
