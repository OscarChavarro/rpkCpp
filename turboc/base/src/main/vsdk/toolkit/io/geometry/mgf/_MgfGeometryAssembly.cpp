#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/io/geometry/mgf/_MgfGeometryAssembly.h"

_MgfGeometryAssembly::_MgfGeometryAssembly(MgfSceneBuilder *inSceneBuilder):
    sceneBuilder(inSceneBuilder),
    currentObjectName(),
    inSurface(FALSE),
    inComplex(FALSE)
{
}

MgfSceneBuilder *
_MgfGeometryAssembly::getSceneBuilder() const {
    return sceneBuilder;
}

const String &
_MgfGeometryAssembly::getCurrentObjectName() const {
    return currentObjectName;
}

void
_MgfGeometryAssembly::setCurrentObjectName(const String &name) {
    currentObjectName = name;
}

BOOLEAN
_MgfGeometryAssembly::isInSurface() const {
    return inSurface;
}

void
_MgfGeometryAssembly::setInSurface(BOOLEAN value) {
    inSurface = value;
}

BOOLEAN
_MgfGeometryAssembly::isInComplex() const {
    return inComplex;
}

void
_MgfGeometryAssembly::setInComplex(BOOLEAN value) {
    inComplex = value;
}
