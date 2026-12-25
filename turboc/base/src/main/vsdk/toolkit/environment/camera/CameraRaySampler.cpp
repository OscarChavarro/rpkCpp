#include "vsdk/toolkit/environment/camera/CameraRaySampler.h"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/environment/camera/CameraSnapshot.h"

CameraRaySampler::CameraRaySampler(const Camera& camera)
    : eyePosition(camera.getPosition()),
      front(camera.getFront()),
      left(camera.getLeft()),
      up(camera.getUp()),
      frontWithScale(camera.getFrontWithScale()),
      upWithScale(camera.getUpWithScale()),
      rightWithScale(camera.getRightWithScale()),
      projectionMode(camera.getProjectionMode()),
      orthogonalZoom(camera.getOrthogonalZoom()),
      viewportXSize(camera.getViewportXSize()),
      viewportYSize(camera.getViewportYSize())
{
}

CameraRaySampler::CameraRaySampler(const CameraSnapshot& snapshot)
    : eyePosition(snapshot.getEyePosition()),
      front(snapshot.getFront()),
      left(snapshot.getLeft()),
      up(snapshot.getUp()),
      frontWithScale(snapshot.getDir()),
      upWithScale(snapshot.getUpWithScale()),
      rightWithScale(snapshot.getRightWithScale()),
      projectionMode(snapshot.getProjectionMode()),
      orthogonalZoom(snapshot.getOrthogonalZoom()),
      viewportXSize(snapshot.getViewportXSize()),
      viewportYSize(snapshot.getViewportYSize())
{
}

/**
@param u horizontal view plane coordinate, from -0.5 at the left edge of the
viewport to 0.5 at its right edge
@param v vertical view plane coordinate, from -0.5 at the bottom edge to 0.5
at the top edge
*/
Ray CameraRaySampler::generateRayFromViewPlane(double u, double v) const
{
    if ( projectionMode == Camera::PROJECTION_MODE_ORTHOGONAL ) {
        double fovFactor = viewportXSize / viewportYSize;
        double duScale = (-fovFactor) * (2 * u / orthogonalZoom);
        double dvScale = 2 * v / orthogonalZoom;
        Vector3Dd origin(
            eyePosition.x() + left.x()*duScale + up.x()*dvScale,
            eyePosition.y() + left.y()*duScale + up.y()*dvScale,
            eyePosition.z() + left.z()*duScale + up.z()*dvScale);
        return Ray(origin, front);
    }

    Vector3Dd direction(
        rightWithScale.x()*u + upWithScale.x()*v + frontWithScale.x(),
        rightWithScale.y()*u + upWithScale.y()*v + frontWithScale.y(),
        rightWithScale.z()*u + upWithScale.z()*v + frontWithScale.z());

    return Ray(eyePosition, direction);
}

Ray CameraRaySampler::generateRay(int x, int y) const
{
    double u = ((double)x - viewportXSize/2.0) / viewportXSize;
    double v = ((viewportYSize - (double)y - 1) - viewportYSize/2.0) / viewportYSize;
    return generateRayFromViewPlane(u, v);
}

Ray CameraRaySampler::generateRay(double x, double y) const
{
    double u = (x - viewportXSize/2.0) / viewportXSize;
    double v = ((viewportYSize - y) - viewportYSize/2.0) / viewportYSize;
    return generateRayFromViewPlane(u, v);
}

Vector3Dd CameraRaySampler::generateDirection(double x, double y) const
{
    double u = (x - viewportXSize/2.0) / viewportXSize;
    double v = ((viewportYSize - y) - viewportYSize/2.0) / viewportYSize;
    double depth = frontWithScale.length();
    return Vector3Dd(
        (rightWithScale.x()*u + upWithScale.x()*v) / depth + front.x(),
        (rightWithScale.y()*u + upWithScale.y()*v) / depth + front.y(),
        (rightWithScale.z()*u + upWithScale.z()*v) / depth + front.z());
}

double CameraRaySampler::getViewPlaneWidth() const
{
    if ( projectionMode == Camera::PROJECTION_MODE_ORTHOGONAL ) {
        return 2.0 * (viewportXSize / viewportYSize) / orthogonalZoom;
    }
    // The scaled frame spans the viewport at distance |frontWithScale|
    return rightWithScale.length() / frontWithScale.length();
}

double CameraRaySampler::getViewPlaneHeight() const
{
    if ( projectionMode == Camera::PROJECTION_MODE_ORTHOGONAL ) {
        return 2.0 / orthogonalZoom;
    }
    return upWithScale.length() / frontWithScale.length();
}

BOOLEAN CameraRaySampler::projectDirection(const Vector3Dd& direction, double* outXRef, double* outYRef) const
{
    if ( projectionMode == Camera::PROJECTION_MODE_ORTHOGONAL ) {
        return FALSE;
    }
    double depth = direction.dotProduct(frontWithScale);
    if ( depth <= 0.0 ) {
        return FALSE;
    }

    // Point of the ray on the plane of the scaled frame, where the viewport
    // spans u, v in [-0.5, 0.5]
    Vector3Dd onPlane = direction.multiply(frontWithScale.dotProduct(frontWithScale) / depth);
    double u = onPlane.dotProduct(rightWithScale) / rightWithScale.dotProduct(rightWithScale);
    double v = onPlane.dotProduct(upWithScale) / upWithScale.dotProduct(upWithScale);
    if ( u < -0.5 || u > 0.5 || v < -0.5 || v > 0.5 ) {
        return FALSE;
    }

    *outXRef = viewportXSize/2.0 + u * viewportXSize;
    *outYRef = viewportYSize/2.0 - v * viewportYSize;
    return TRUE;
}
