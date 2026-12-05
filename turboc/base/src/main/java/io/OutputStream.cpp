#include "vsdk/toolkit/common/VSDK.h"
#include "java/io/OutputStream.h"

const Class OutputStream::CLASS = { "OutputStream", NULL };

const Class *
OutputStream::getClass() const {
    return &CLASS;
}

BOOLEAN
OutputStream::instanceOf(const Class &type) const {
    return type.isAssignableFrom(getClass());
}
