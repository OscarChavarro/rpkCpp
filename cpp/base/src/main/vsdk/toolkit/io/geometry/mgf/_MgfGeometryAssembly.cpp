#include "vsdk/toolkit/io/geometry/mgf/_MgfGeometryAssembly.h"

_MgfGeometryAssembly::_MgfGeometryAssembly(MgfSceneBuilder *inSceneBuilder):
    sceneBuilder(inSceneBuilder),
    currentObjectName(),
    inSurface(false),
    inComplex(false)
{
}

MgfSceneBuilder *
_MgfGeometryAssembly::getSceneBuilder() const {
    return sceneBuilder;
}

const java::String &
_MgfGeometryAssembly::getCurrentObjectName() const {
    return currentObjectName;
}

void
_MgfGeometryAssembly::setCurrentObjectName(const java::String &name) {
    currentObjectName = name;
}

bool
_MgfGeometryAssembly::isInSurface() const {
    return inSurface;
}

void
_MgfGeometryAssembly::setInSurface(bool value) {
    inSurface = value;
}

bool
_MgfGeometryAssembly::isInComplex() const {
    return inComplex;
}

void
_MgfGeometryAssembly::setInComplex(bool value) {
    inComplex = value;
}
