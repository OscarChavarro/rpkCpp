#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/shaftCulling/ShaftPolygon.h"

ShaftPolygon::ShaftPolygon():
    normal(),
    planeConstant(0.0),
    bounds(AxisAlignedBoundingBox::empty()),
    vertex(),
    numberOfVertices(0)
{
}

int
ShaftPolygon::getMaximumVertices() {
    return MAXIMUM_VERTICES;
}

const Vector3Dd &
ShaftPolygon::getNormal() const {
    return normal;
}

double
ShaftPolygon::getPlaneConstant() const {
    return planeConstant;
}

const AxisAlignedBoundingBox &
ShaftPolygon::getBounds() const {
    return bounds;
}

int
ShaftPolygon::getNumberOfVertices() const {
    return numberOfVertices;
}

const Vector3Dd &
ShaftPolygon::getVertex(const int index) const {
    return vertex[index];
}

void
ShaftPolygon::setPlane(const Vector3Dd &inNormal, const double inPlaneConstant) {
    normal = inNormal;
    planeConstant = inPlaneConstant;
}

void
ShaftPolygon::setVertices(const Vector3Dd *inVerticesRef, const int inNumberOfVertices) {
    if ( inNumberOfVertices < 0 || inNumberOfVertices > MAXIMUM_VERTICES ) {
        Logger::reportMessage("ShaftPolygon", Logger::FATAL_ERROR, "setVertices", "Too many vertices for a shaft polygon");
    }
    numberOfVertices = inNumberOfVertices;
    bounds = AxisAlignedBoundingBox::empty();
    for ( int i = 0; i < numberOfVertices; i++ ) {
        vertex[i] = inVerticesRef[i];
        bounds = bounds.expandedBy(vertex[i]);
    }
}
