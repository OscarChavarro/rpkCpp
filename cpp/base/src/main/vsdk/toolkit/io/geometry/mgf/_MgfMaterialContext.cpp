#include "vsdk/toolkit/io/geometry/mgf/_MgfMaterialContext.h"

_MgfMaterialContext::_MgfMaterialContext():
    material(),
    clock(0)
{
}

_MgfMaterialContext::_MgfMaterialContext(const MgfMaterial &inMaterial, int inClock):
    material(inMaterial),
    clock(inClock)
{
}

const MgfMaterial &
_MgfMaterialContext::getMaterial() const {
    return material;
}

MgfMaterial &
_MgfMaterialContext::getMaterial() {
    return material;
}

void
_MgfMaterialContext::replaceMaterial(const MgfMaterial &value) {
    material = value;
    clock++;
}

int
_MgfMaterialContext::getClock() const {
    return clock;
}

void
_MgfMaterialContext::markChanged() {
    clock++;
}

void
_MgfMaterialContext::markUsed() {
    clock = 0;
}
