#include "vsdk/toolkit/io/geometry/mgf/_MgfVertexContext.h"

_MgfVertexContext::_MgfVertexContext():
    point(),
    normal(),
    clock(0),
    transformId(0),
    builderVertex(-1),
    builderPoint()
{
}

_MgfVertexContext
_MgfVertexContext::defaultVertex() {
    _MgfVertexContext vertex;
    vertex.point = Vector3Dd(0.0, 0.0, 0.0);
    vertex.normal = Vector3Dd(0.0, 0.0, 0.0);
    vertex.clock = 1;
    return vertex;
}

const Vector3Dd &
_MgfVertexContext::getPoint() const {
    return point;
}

void
_MgfVertexContext::setPoint(const Vector3Dd &value) {
    point = value;
    clock++;
}

const Vector3Dd &
_MgfVertexContext::getNormal() const {
    return normal;
}

void
_MgfVertexContext::setNormal(const Vector3Dd &value) {
    normal = value;
    clock++;
}

void
_MgfVertexContext::markChanged() {
    clock++;
}

int
_MgfVertexContext::getClock() const {
    return clock;
}

long
_MgfVertexContext::getTransformId() const {
    return transformId;
}

int
_MgfVertexContext::getBuilderVertex() const {
    return builderVertex;
}

const Vector3Dd &
_MgfVertexContext::getBuilderPoint() const {
    return builderPoint;
}

void
_MgfVertexContext::setBuilderVertex(int handle, const Vector3Dd &transformedPoint, long inTransformId) {
    builderVertex = handle;
    builderPoint = transformedPoint;
    transformId = inTransformId;
}

void
_MgfVertexContext::markUsed() {
    clock = 0;
}
