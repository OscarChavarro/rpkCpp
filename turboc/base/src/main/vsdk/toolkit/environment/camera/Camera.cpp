#include "vsdk/toolkit/common/Cpp98Support.h"
#include "vsdk/toolkit/environment/geometry/surface/InfinitePlane.h"
#include <math.h>
#include <stdio.h>

#include "java/lang/String.h"
#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/environment/camera/CameraSnapshot.h"
#ifdef PI
#undef PI
#endif
static const double PI = 3.14159265358979323846;

static inline double degreesToRadians(double degrees) {
    return degrees * PI / 180.0;
}

static String doubleToStr(double val) {
    char buf[64];
    snprintf(buf, sizeof(buf), "%g", val);
    return String(buf);
}

Camera::Camera()
    : up(0, 0, 1),
      front(0, 1, 0),
      left(-1, 0, 0),
      position(0, -5, 1),
      focalDistance(10),
      projectionMode(PROJECTION_MODE_PERSPECTIVE),
      fov(60),
      orthogonalZoom(1),
      nearPlaneDistance(0.05),
      farPlaneDistance(100),
      viewportXSize(320),
      viewportYSize(320),
      modificationVersion(0) {
    updateVectors();
}

Camera::Camera(const Camera& other)
    : Entity(other),
      up(other.up),
      front(other.front),
      left(other.left),
      position(other.position),
      focalDistance(other.focalDistance),
      projectionMode(other.projectionMode),
      fov(other.fov),
      orthogonalZoom(other.orthogonalZoom),
      nearPlaneDistance(other.nearPlaneDistance),
      farPlaneDistance(other.farPlaneDistance),
      name(other.name),
      viewportXSize(other.viewportXSize),
      viewportYSize(other.viewportYSize),
      modificationVersion(0) {
    updateVectors();
}

Matrix4x4d Camera::getNormalizingTransformation() const {
    return normalizingTransformation;
}

long Camera::getModificationVersion() const {
    return modificationVersion;
}

void Camera::markModified() {
    modificationVersion++;
}

String Camera::getName() const {
    return name;
}

void Camera::setName(const String& n) {
    name = n;
    markModified();
}

double Camera::getViewportXSize() const {
    return viewportXSize;
}

double Camera::getViewportYSize() const {
    return viewportYSize;
}

Vector3Dd Camera::getPosition() const {
    return position;
}

void Camera::setPosition(const Vector3Dd& pos) {
    position = Vector3Dd(pos);
    markModified();
}

Vector3Dd Camera::getFocusedPosition() const {
    Vector3Dd partial = front.multiply(focalDistance);
    return position.add(partial);
}

void Camera::setFocusedPositionDirect(const Vector3Dd& focusedPosition) {
    Vector3Dd partial = focusedPosition.subtract(position);
    front = Vector3Dd(partial);
    focalDistance = front.length();
    front = front.normalized();
    markModified();
}

void Camera::setFocusedPositionMaintainingOrthogonality(const Vector3Dd& focusedPosition) {
    front = focusedPosition.subtract(position);
    focalDistance = front.length();
    front = front.normalized();

    left = orthogonalLeft(up);

    up = front.crossProduct(left);
    up = up.normalized();
    markModified();
}

Vector3Dd Camera::getUp() const {
    return up;
}

Vector3Dd Camera::getFrontWithScale() const {
    return frontWithScale;
}

Vector3Dd Camera::getUpWithScale() const {
    return upWithScale;
}

Vector3Dd Camera::getRightWithScale() const {
    return rightWithScale;
}

Vector3Dd Camera::getFront() const {
    return front;
}

Vector3Dd Camera::getLeft() const {
    return left;
}

void Camera::setUpDirect(const Vector3Dd& newUp) {
    up = Vector3Dd(newUp);
    markModified();
}

void Camera::setLeftDirect(const Vector3Dd& newLeft) {
    left = Vector3Dd(newLeft);
    markModified();
}

void Camera::setUpMaintainingOrthogonality(const Vector3Dd& newUp) {
    Vector3Dd normalizedUp = newUp.normalized();

    left = orthogonalLeft(normalizedUp);

    up = front.crossProduct(left);
    up = up.normalized();
    markModified();
}

double Camera::getFov() const {
    return fov;
}

void Camera::setFov(double newFov) {
    fov = newFov;
    markModified();
}

double Camera::getNearPlaneDistance() const {
    return nearPlaneDistance;
}

void Camera::setNearPlaneDistance(double newNearPlaneDistance) {
    nearPlaneDistance = newNearPlaneDistance;
    markModified();
}

double Camera::getFarPlaneDistance() const {
    return farPlaneDistance;
}

void Camera::setFarPlaneDistance(double newFarPlaneDistance) {
    farPlaneDistance = newFarPlaneDistance;
    markModified();
}

int Camera::getProjectionMode() const {
    return projectionMode;
}

void Camera::setProjectionMode(int newProjectionMode) {
    projectionMode = newProjectionMode;
    markModified();
}

double Camera::getOrthogonalZoom() const {
    return orthogonalZoom;
}

void Camera::setOrthogonalZoom(double newOrthogonalZoom) {
    orthogonalZoom = newOrthogonalZoom;
    markModified();
}

void Camera::updateViewportResize(int dx, int dy) {
    viewportXSize = dx;
    viewportYSize = dy;
    updateVectors();
    markModified();
}

/**
@return the unit vector orthogonal to `referenceUp` and `front`. If they are
parallel, current `left` is kept, made orthogonal to `front`.
*/
Vector3Dd Camera::orthogonalLeft(const Vector3Dd& referenceUp) const {
    Vector3Dd candidate = referenceUp.crossProduct(front);
    if ( candidate.length() < VSDK::EPSILON ) {
        candidate = left.subtract(front.multiply(left.dotProduct(front)));
    }
    if ( candidate.length() < VSDK::EPSILON ) {
        Vector3Dd axis = Cpp98Support::abs(front.x()) < 0.5 ? Vector3Dd(1, 0, 0) : Vector3Dd(0, 1, 0);
        candidate = axis.crossProduct(front);
    }
    return candidate.normalized();
}

void Camera::updateVectors() {
    up = up.normalized();
    left = left.normalized();
    front = front.normalized();
    if ( Cpp98Support::abs(up.crossProduct(front).dotProduct(left)) < VSDK::EPSILON ) {
        // The vectors are not a base: two of them are parallel
        left = orthogonalLeft(up);
        up = front.crossProduct(left).normalized();
    }

    // An empty viewport (i.e. a minimized window) is taken as one pixel
    double fovFactor = (viewportXSize < 1.0 ? 1.0 : viewportXSize) /
        (viewportYSize < 1.0 ? 1.0 : viewportYSize);
    frontWithScale = front.multiply(0.5);
    upWithScale = up.multiply(tan(degreesToRadians(fov / 2.0)));
    rightWithScale = left.multiply(-fovFactor * tan(degreesToRadians(fov / 2.0)));

    Vector3Dd VRP = position.add(front.multiply(nearPlaneDistance));
    Matrix4x4d T1 = Matrix4x4d().translation(VRP.multiply(-1));

    Matrix4x4d R1 = getRotation();
    R1 = R1.invert();

    Matrix4x4d R2 = Matrix4x4d().eulerAnglesRotation(
        degreesToRadians(90),
        degreesToRadians(-90),
        0);
    Matrix4x4d RTOTAL = R2.multiply(R1);

    Matrix4x4d T2 = Matrix4x4d().translation(0, 0, -nearPlaneDistance);

    Matrix4x4d S1 = Matrix4x4d();
    double ddx = rightWithScale.length();
    double ddy = upWithScale.length();
    S1 = S1.scale(ddx, ddy, 1);
    S1 = S1.invert();

    // Proportional scaling such that the near clipping plane is at distance 1
    // from the center of projection
    double ddz = nearPlaneDistance > 0.0 ? 1.0/nearPlaneDistance : 1.0;
    Matrix4x4d S2 = Matrix4x4d().scale(ddz, ddz, ddz);

    // Translate the center of projection to <0, 0, 1>, where
    // `Matrix4x4d::canonicalPerspectiveProjection` expects it, and the near
    // clipping plane to z = 0
    Matrix4x4d T3 = Matrix4x4d().translation(0, 0, 1);

    normalizingTransformation = T3.multiply(S2.multiply(S1.multiply(T2.multiply(RTOTAL.multiply(T1)))));
}

void Camera::setRotation(const Matrix4x4d& R) {
    up = up.withX(R.get(0, 2));
    up = up.withY(R.get(1, 2));
    up = up.withZ(R.get(2, 2));
    up = up.normalized();

    front = front.withX(R.get(0, 0));
    front = front.withY(R.get(1, 0));
    front = front.withZ(R.get(2, 0));
    front = front.normalized();

    left = left.withX(R.get(0, 1));
    left = left.withY(R.get(1, 1));
    left = left.withZ(R.get(2, 1));
    left = left.normalized();
    markModified();
}

Matrix4x4d Camera::getRotation() const {
    Matrix4x4d R = Matrix4x4d()
        .withVal(0, 0, front.x()).withVal(0, 1, left.x()).withVal(0, 2, up.x())
        .withVal(1, 0, front.y()).withVal(1, 1, left.y()).withVal(1, 2, up.y())
        .withVal(2, 0, front.z()).withVal(2, 1, left.z()).withVal(2, 2, up.z());
    return R;
}

Matrix4x4d Camera::calculateViewVolumeMatrix() const {
    double aspect = viewportXSize / viewportYSize;
    Matrix4x4d P = Matrix4x4d();

    switch (projectionMode) {
        case PROJECTION_MODE_ORTHOGONAL:
            P = P.orthogonalProjection(-aspect / orthogonalZoom,
                                       aspect / orthogonalZoom,
                                       -1 / orthogonalZoom, 1 / orthogonalZoom,
                                       nearPlaneDistance, farPlaneDistance);
            break;
        case PROJECTION_MODE_PERSPECTIVE: {
            double upDistance = nearPlaneDistance * tan(degreesToRadians(fov / 2.0));
            double downDistance = -upDistance;
            double leftDistance = aspect * downDistance;
            double rightDistance = aspect * upDistance;
            P = P.frustumProjection(leftDistance, rightDistance,
                                    downDistance, upDistance,
                                    nearPlaneDistance, farPlaneDistance);
            break;
        }
    }
    return P;
}

Matrix4x4d Camera::calculateTransformationMatrix() const {
    Matrix4x4d R1 = getRotation();
    R1 = R1.invert();

    Matrix4x4d T1 = Matrix4x4d().translation(-position.x(), -position.y(), -position.z());
    Matrix4x4d R_adic2 = Matrix4x4d().axisRotation(degreesToRadians(90), 0, 0, 1);
    Matrix4x4d R_adic1 = Matrix4x4d().axisRotation(degreesToRadians(-90), 1, 0, 0);

    Matrix4x4d R = R_adic1.multiply(R_adic2.multiply(R1.multiply(T1)));
    return R;
}

Matrix4x4d Camera::calculateProjectionMatrix() const {
    Matrix4x4d P = calculateViewVolumeMatrix();
    Matrix4x4d R = calculateTransformationMatrix();
    return P.multiply(R);
}

float* Camera::toColumnMajorFloatArray() const {
    return calculateProjectionMatrix().exportToFloatArrayColumnOrder();
}

String Camera::toString() const {
    String msg = "<Camera>:\n";
    msg += "  - Name: \"" + name + "\"\n";

    if (projectionMode == PROJECTION_MODE_PERSPECTIVE) {
        msg += "  - Camera in PERSPECTIVE projection mode\n";
    } else if (projectionMode == PROJECTION_MODE_ORTHOGONAL) {
        msg += "  - Camera in PARALLEL projection mode\n";
        msg += "  - Orthogonal zoom = ";
        msg += doubleToStr(orthogonalZoom);
        msg += "\n";
    } else {
        msg += "  - UNKNOWN Camera projection mode!\n";
    }

    msg += "  - eyePosition(x, y, z) = (";
    msg += doubleToStr(position.x());
    msg += ", ";
    msg += doubleToStr(position.y());
    msg += ", ";
    msg += doubleToStr(position.z());
    msg += ")\n";

    Vector3Dd focusedPos = position.add(front.multiply(focalDistance));
    msg += "  - focusedPointPosition(x, y, z) = (";
    msg += doubleToStr(focusedPos.x());
    msg += ", ";
    msg += doubleToStr(focusedPos.y());
    msg += ", ";
    msg += doubleToStr(focusedPos.z());
    msg += ")\n";

    Matrix4x4d R = getRotation();
    double yaw = R.obtainEulerYawAngle();
    double pitch = R.obtainEulerPitchAngle();
    double roll = R.obtainEulerRollAngle();

    msg += "  - Rotation yaw/pitch/roll (RAD): <";
    msg += doubleToStr(yaw);
    msg += ", ";
    msg += doubleToStr(pitch);
    msg += ", ";
    msg += doubleToStr(roll);
    msg += ">\n";

    msg += "  - Reference frame:\n";
    msg += "    . Vector UP = (";
    msg += doubleToStr(up.x());
    msg += ", ";
    msg += doubleToStr(up.y());
    msg += ", ";
    msg += doubleToStr(up.z());
    msg += ") (length ";
    msg += doubleToStr(up.length());
    msg += ")\n";
    msg += "    . Vector FRONT = (";
    msg += doubleToStr(front.x());
    msg += ", ";
    msg += doubleToStr(front.y());
    msg += ", ";
    msg += doubleToStr(front.z());
    msg += ") (length ";
    msg += doubleToStr(front.length());
    msg += ")\n";
    msg += "    . Vector LEFT = (";
    msg += doubleToStr(left.x());
    msg += ", ";
    msg += doubleToStr(left.y());
    msg += ", ";
    msg += doubleToStr(left.z());
    msg += ") (length ";
    msg += doubleToStr(left.length());
    msg += ")\n";

    msg += "  - fov = ";
    msg += doubleToStr(fov);
    msg += "\n";
    msg += "  - nearPlaneDistance = ";
    msg += doubleToStr(nearPlaneDistance);
    msg += "\n";
    msg += "  - farPlaneDistance = ";
    msg += doubleToStr(farPlaneDistance);
    msg += "\n";
    msg += "  - Viewport size in pixels = (";
    msg += doubleToStr(viewportXSize);
    msg += ", ";
    msg += doubleToStr(viewportYSize);
    msg += ")\n";

    return msg;
}

CameraSnapshot* Camera::exportToCameraSnapshot() const
{
    return exportToCameraSnapshot(((int)(viewportXSize)), ((int)(viewportYSize)));
}

CameraSnapshot* Camera::exportToCameraSnapshot(int viewportXSizeIn, int viewportYSizeIn) const
{
    Camera tmp(*this);
    tmp.viewportXSize = viewportXSizeIn;
    tmp.viewportYSize = viewportYSizeIn;
    tmp.updateVectors();
    return new CameraSnapshot(
        tmp.position,
        tmp.front,
        tmp.left,
        tmp.up,
        tmp.projectionMode,
        tmp.orthogonalZoom,
        tmp.viewportXSize,
        tmp.viewportYSize,
        tmp.frontWithScale,
        tmp.upWithScale,
        tmp.rightWithScale,
        tmp.nearPlaneDistance,
        tmp.farPlaneDistance);
}

BOOLEAN Camera::projectPoint(const Vector3Dd& worldPosition, Vector3Dd* outPixelRef)
{
    if ( projectionMode == PROJECTION_MODE_ORTHOGONAL ) {
        Vector3Dd pixel;
        if ( !projectPointUsingRayMethod(worldPosition, &pixel) ) {
            return FALSE;
        }
        if ( pixel.x() < 0.0 || pixel.x() > viewportXSize ||
             pixel.y() < 0.0 || pixel.y() > viewportYSize ) {
            return FALSE;
        }
        *outPixelRef = pixel;
        return TRUE;
    }

    Vector3Dd p = getNormalizingTransformation().multiply(worldPosition);
    // Distance to the center of projection, which is at <0, 0, 1>
    double depth = 1.0 - p.z();

    if ( depth <= 0.0 ) {
        return FALSE;
    }
    p = Vector3Dd(p.x() / depth, p.y() / depth, 0.0);

    if ( p.x() < -1.0 || p.x() > 1.0 || p.y() < -1.0 || p.y() > 1.0 ) {
        return FALSE;
    }

    *outPixelRef = Vector3Dd(
        (p.x() + 1.0)/2.0 * getViewportXSize(),
        getViewportYSize() - (p.y() + 1.0)/2.0 * getViewportYSize(),
        0.0);
    return TRUE;
}

BOOLEAN Camera::projectPointUsingRayMethod(const Vector3Dd& inPoint,
                                        Vector3Dd* outProjectedRef)
{
    // 1. Calculate vectors
    Vector3Dd upCopy;
    Vector3Dd rightCopy;
    double fovFactor;
    double scaleFactor;

    fovFactor = viewportXSize/viewportYSize;
    updateVectors(); // Should be made a prerequisite for efficiency!

    // 2. Calculate projection plane
    Vector3Dd p;
    Vector3Dd center;

    center = front;
    p = getPosition();
    center = center.normalized();
    center = center.add(p);
    InfinitePlane viewPlane(front.multiply(-1), center);

    // 3. Calculate projected global coordinates XYZ
    Vector3Dd projected;

    if ( projectionMode == PROJECTION_MODE_ORTHOGONAL ) {
        projected = (viewPlane.projectPoint(inPoint).subtract(center)).multiply(orthogonalZoom);
    }
    else {
        // 3.1. Vector calculation for perspective case
        upCopy = up;
        rightCopy = left.multiply(-1);
        scaleFactor = 1.0/tan((fov/2) * M_PI / 180.0);
        upCopy = upCopy.normalized();
        upCopy = upCopy.multiply(scaleFactor);
        rightCopy = rightCopy.normalized();
        rightCopy = rightCopy.multiply(scaleFactor).multiply(1/fovFactor);

        // 3.2. Calculate projector for perspective case
        Ray r(p, inPoint.subtract(p));

        // 3.3. Project point in view plane from perspective eyepoint
        /// OWN: deleted in this function.
        Ray* hit = viewPlane.doIntersectionFirstHit(r);
        if ( hit == NULL ||
             r.getDirection().length() < VSDK::EPSILON ) {
            delete hit;
            return FALSE;
        }
        projected = hit->getOrigin().add(hit->getDirection().multiply(hit->getT())).subtract(center);
        delete hit;
    }

    // 4. Scale point to viewport
    double x;
    double y;

    if ( projectionMode == PROJECTION_MODE_ORTHOGONAL ) {
        x = viewportXSize/2 + (projected.dotProduct(left.multiply(-1)))/(2*fovFactor)*viewportXSize;
        y = (((projected.dotProduct(up)*-1)+1)/2)*viewportYSize;
    }
    else {
        x = (projected.dotProduct(rightCopy)/2+0.5)*viewportXSize;
        y = (1-(projected.dotProduct(upCopy)/2+0.5))*viewportYSize;
    }

    *outProjectedRef = Vector3Dd(x, y, 0.0);
    return TRUE;
}

const Class Camera::CLASS = { "Camera", &Entity::CLASS };

const Class *
Camera::getClass() const
{
    return &CLASS;
}
