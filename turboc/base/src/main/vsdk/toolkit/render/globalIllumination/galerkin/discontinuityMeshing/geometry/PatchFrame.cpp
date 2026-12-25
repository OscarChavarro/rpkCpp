#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/geometry/PatchFrame.h"

PatchFrame::PatchFrame():
    origin(),
    xAxis(1.0, 0.0, 0.0),
    yAxis(0.0, 1.0, 0.0),
    normal(0.0, 0.0, 1.0)
{
}

PatchFrame::PatchFrame(const PlanarFace &face):
    origin(face.getPosition(0)),
    xAxis(),
    yAxis(),
    normal(face.getNormal())
{
    const Vector3Dd edge = face.getPosition(1).subtract(origin);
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
    return origin.add(xAxis.multiply(point.x())).add(yAxis.multiply(point.y()));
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
