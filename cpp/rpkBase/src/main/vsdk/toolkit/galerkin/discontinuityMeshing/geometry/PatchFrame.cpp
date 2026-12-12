#include "vsdk/toolkit/environment/geometry/elements/RpkVertex.h"
#include "vsdk/toolkit/galerkin/discontinuityMeshing/geometry/PatchFrame.h"

PatchFrame::PatchFrame():
    origin(),
    xAxis(1.0, 0.0, 0.0),
    yAxis(0.0, 1.0, 0.0),
    normal(0.0, 0.0, 1.0)
{
}

PatchFrame::PatchFrame(const Patch *patch):
    origin(*patch->getVertices()[0]->point),
    xAxis(),
    yAxis(),
    normal(patch->getNormal())
{
    const Vector3Dd edge = patch->getVertices()[1]->point->subtract(origin);
    // Remove the normal component, so that the frame is orthonormal even when
    // the stored normal and the edge are not exactly perpendicular
    xAxis = edge.subtract(normal.multiply(edge.dotProduct(normal))).normalizedFast();
    yAxis = normal.crossProduct(xAxis);
}

Vector2Dd
PatchFrame::toPlane(const Vector3Dd &point) const {
    const Vector3Dd d = point.subtract(origin);
    return Vector2Dd(d.dotProduct(xAxis), d.dotProduct(yAxis));
}

Vector3Dd
PatchFrame::toSpace(const Vector2Dd &point) const {
    return origin.add(xAxis.multiply(point.x)).add(yAxis.multiply(point.y));
}

const Vector3Dd &
PatchFrame::getOrigin() const {
    return origin;
}

const Vector3Dd &
PatchFrame::getXAxis() const {
    return xAxis;
}

const Vector3Dd &
PatchFrame::getYAxis() const {
    return yAxis;
}

const Vector3Dd &
PatchFrame::getNormal() const {
    return normal;
}
