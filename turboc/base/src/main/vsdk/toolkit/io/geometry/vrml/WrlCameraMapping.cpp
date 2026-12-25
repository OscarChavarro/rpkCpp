#include "vsdk/toolkit/common/VSDK.h"
#include <math.h>
#include "vsdk/toolkit/io/geometry/vrml/WrlCameraMapping.h"
#include "vsdk/toolkit/io/geometry/vrml/WrlTransformDecomposition.h"

const double WrlCameraMapping::DEFAULT_FIELD_OF_VIEW = 0.785398;

static double
aspectOf(const Camera &camera)
{
    double width = camera.getViewportXSize();
    double height = camera.getViewportYSize();
    return (width < 1.0 ? 1.0 : width) / (height < 1.0 ? 1.0 : height);
}

/// A direction through the linear part of an affine map (column vectors, as `multiply`)
static Vector3Dd
direction(const Matrix4x4d &map, const Vector3Dd &v)
{
    return map.withoutTranslation().multiply(v);
}

/// a without its component along the unit vector b, normalized
static Vector3Dd
orthogonalTo(const Vector3Dd &a, const Vector3Dd &b)
{
    return a.subtract(b.multiply(a.dotProduct(b))).normalized();
}


double
WrlCameraMapping::getDefaultFieldOfView()
{
    return DEFAULT_FIELD_OF_VIEW;
}

double
WrlCameraMapping::verticalDegrees(double fieldOfView, double aspect)
{
    double vertical = fieldOfView;
    if ( aspect < 1.0 ) {
        // The width is the smaller side
        vertical = 2.0 * atan(tan(fieldOfView / 2.0) / aspect);
    }
    return vertical * 180.0 / M_PI;
}

double
WrlCameraMapping::fieldOfViewOf(double verticalDegrees, double aspect)
{
    double vertical = verticalDegrees * M_PI / 180.0;
    if ( aspect < 1.0 ) {
        return 2.0 * atan(tan(vertical / 2.0) * aspect);
    }
    return vertical;
}

void
WrlCameraMapping::applyViewpoint(
    const Vector3Dd &position,
    const Vector3Dd &axis,
    double angle,
    double fieldOfView,
    const Matrix4x4d &placement,
    Camera *cameraRef)
{
    Matrix4x4d rotation = Matrix4x4d().axisRotation(angle, axis);
    Vector3Dd front = direction(placement, direction(rotation, Vector3Dd(0, 0, -1))).normalized();
    Vector3Dd up = orthogonalTo(
        direction(placement, direction(rotation, Vector3Dd(0, 1, 0))), front);
    Vector3Dd where = placement.multiply(position);

    cameraRef->setPosition(where);
    cameraRef->setFocusedPositionDirect(where.add(front));
    cameraRef->setUpDirect(up);
    cameraRef->setLeftDirect(up.crossProduct(front));
    cameraRef->setFov(verticalDegrees(fieldOfView, aspectOf(*cameraRef)));
    cameraRef->updateVectors();
}

void
WrlCameraMapping::computeViewpoint(
    const Camera &camera,
    const Matrix4x4d &toViewpoint,
    Vector3Dd *positionRef,
    Vector3Dd *axisRef,
    double *angleRef,
    double *fieldOfViewRef)
{
    Vector3Dd front = direction(toViewpoint, camera.getFront()).normalized();
    Vector3Dd up = orthogonalTo(direction(toViewpoint, camera.getUp()), front);
    Vector3Dd right = front.crossProduct(up);

    // The rotation that takes +X, +Y and -Z of the Viewpoint to right, up and front
    Matrix4x4d rotation = Matrix4x4d()
        .withVal(0, 0, right.x()).withVal(0, 1, up.x()).withVal(0, 2, -front.x())
        .withVal(1, 0, right.y()).withVal(1, 1, up.y()).withVal(1, 2, -front.y())
        .withVal(2, 0, right.z()).withVal(2, 1, up.z()).withVal(2, 2, -front.z());
    WrlTransformDecomposition::axisAngleOf(rotation, axisRef, angleRef);
    *positionRef = toViewpoint.multiply(camera.getPosition());
    *fieldOfViewRef = fieldOfViewOf(camera.getFov(), aspectOf(camera));
}
