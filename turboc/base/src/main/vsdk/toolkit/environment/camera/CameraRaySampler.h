#ifndef __CAMERA_RAY_SAMPLER__
#define __CAMERA_RAY_SAMPLER__

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"

class Camera;
class CameraSnapshot;

/**
Generates the rays of a camera model through positions of its viewport, and
maps directions back to viewport positions.

A sampler copies the camera state it needs when it is built (eye position,
viewing frame, the scaled frame of `Camera::updateVectors`, projection mode,
orthogonal zoom and viewport size), so it does not change when the camera
changes later, and it can be shared by threads that trace one image.

Viewport positions are continuous: x grows to the right from 0 to the
viewport width, y grows downwards from 0 at the top edge to the viewport
height, so the pixel (i, j) covers [i, i + 1] x [j, j + 1] and its center is
(i + 0.5, j + 0.5).
*/
class CameraRaySampler {
private:
    Vector3Dd eyePosition;
    Vector3Dd front;
    Vector3Dd left;
    Vector3Dd up;
    Vector3Dd frontWithScale;
    Vector3Dd upWithScale;
    Vector3Dd rightWithScale;
    int projectionMode;
    double orthogonalZoom;
    double viewportXSize;
    double viewportYSize;

    Ray generateRayFromViewPlane(double u, double v) const;

public:
    /**
    @param camera camera whose state is copied; its scaled frame is the one
    of its last `updateVectors()` call
    */
    explicit CameraRaySampler(const Camera& camera);
    explicit CameraRaySampler(const CameraSnapshot& snapshot);

    /** @return origin of the perspective rays */
    const Vector3Dd& getEyePosition() const { return eyePosition; }
    /** @return unit viewing direction */
    const Vector3Dd& getFront() const { return front; }
    /** @return unit direction to the left of the image */
    const Vector3Dd& getLeft() const { return left; }
    /** @return unit direction to the top of the image */
    const Vector3Dd& getUp() const { return up; }
    int getProjectionMode() const { return projectionMode; }
    double getViewportXSize() const { return viewportXSize; }
    double getViewportYSize() const { return viewportYSize; }

    /**
    Ray through the lower left corner of pixel (x, y), that is, the viewport
    position (x, y + 1): the ray `Camera::generateRay` used to give.
    In perspective projection the ray starts at the eye position and its
    direction is not normalized (its component along the viewing direction
    is 0.5); in orthogonal projection it starts on the plane of the eye and
    its direction is the viewing direction.
    */
    Ray generateRay(int x, int y) const;

    /**
    Ray through the viewport position (x, y), as `generateRay(int, int)`.
    For example, (i + 0.5, j + 0.5) is the center of pixel (i, j), and
    (i + r1, j + r2) with r1, r2 uniform in [0, 1) samples it.
    */
    Ray generateRay(double x, double y) const;

    /**
    Perspective projection: direction from the eye through the viewport
    position (x, y), scaled so that its component along the viewing
    direction is 1, that is, the point of the plane perpendicular to the
    viewing direction at distance 1 from the eye, minus the eye position.
    It is generateRay(x, y).getDirection() up to that scale.
    */
    Vector3Dd generateDirection(double x, double y) const;

    /**
    @return width of the image on the plane perpendicular to the viewing
    direction at distance 1 from the eye (perspective projection), or on the
    view plane (orthogonal projection). The area of a pixel on that plane is
    getViewPlaneWidth() * getViewPlaneHeight() / (viewport width * height).
    */
    double getViewPlaneWidth() const;

    /**
    @return height of the image on the plane of getViewPlaneWidth()
    */
    double getViewPlaneHeight() const;

    /**
    Inverse of generateRay(double, double) in perspective projection: the
    viewport position that a ray from the eye with the given direction goes
    through.
    @param direction direction from the eye, of any non zero length
    @param outXRef viewport x of the position, set when the result is TRUE
    @param outYRef viewport y of the position, set when the result is TRUE
    @return FALSE if the projection is orthogonal, or the direction does not
    point to the front of the eye, or it misses the viewport
    */
    /// BORROW: `outXRef`, `outYRef`: valid during the call; never deleted here.
    BOOLEAN projectDirection(const Vector3Dd& direction, double* outXRef, double* outYRef) const;
};

#endif
