package vsdk.toolkit.environment.camera;

import vsdk.toolkit.common.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.element.Ray;

/**
Generates the rays of a camera model through positions of its viewport, and
maps directions back to viewport positions.

A sampler copies the camera state it needs when it is built (eye position,
viewing frame, the scaled frame of `Camera.updateVectors`, projection mode,
orthogonal zoom and viewport size), so it does not change when the camera
changes later, and it can be shared by threads that trace one image.

Viewport positions are continuous: x grows to the right from 0 to the
viewport width, y grows downwards from 0 at the top edge to the viewport
height, so the pixel (i, j) covers [i, i + 1] x [j, j + 1] and its center is
(i + 0.5, j + 0.5).
*/
public final class CameraRaySampler
{
    private final Vector3Dd eyePosition;
    private final Vector3Dd front;
    private final Vector3Dd left;
    private final Vector3Dd up;
    private final Vector3Dd frontWithScale;
    private final Vector3Dd upWithScale;
    private final Vector3Dd rightWithScale;
    private final int projectionMode;
    private final double orthogonalZoom;
    private final double viewportXSize;
    private final double viewportYSize;

    /**
    @param camera camera whose state is copied; its scaled frame is the one
    of its last `updateVectors()` call
    */
    public CameraRaySampler(Camera camera)
    {
        eyePosition = camera.getPosition();
        front = camera.getFront();
        left = camera.getLeft();
        up = camera.getUp();
        frontWithScale = camera.getFrontWithScale();
        upWithScale = camera.getUpWithScale();
        rightWithScale = camera.getRightWithScale();
        projectionMode = camera.getProjectionMode();
        orthogonalZoom = camera.getOrthogonalZoom();
        viewportXSize = camera.getViewportXSize();
        viewportYSize = camera.getViewportYSize();
    }

    public CameraRaySampler(CameraSnapshot snapshot)
    {
        eyePosition = snapshot.getEyePosition();
        front = snapshot.getFront();
        left = snapshot.getLeft();
        up = snapshot.getUp();
        frontWithScale = snapshot.getDir();
        upWithScale = snapshot.getUpWithScale();
        rightWithScale = snapshot.getRightWithScale();
        projectionMode = snapshot.getProjectionMode();
        orthogonalZoom = snapshot.getOrthogonalZoom();
        viewportXSize = snapshot.getViewportXSize();
        viewportYSize = snapshot.getViewportYSize();
    }

    /** @return origin of the perspective rays */
    public Vector3Dd getEyePosition()
    {
        return eyePosition;
    }

    /** @return unit viewing direction */
    public Vector3Dd getFront()
    {
        return front;
    }

    /** @return unit direction to the left of the image */
    public Vector3Dd getLeft()
    {
        return left;
    }

    /** @return unit direction to the top of the image */
    public Vector3Dd getUp()
    {
        return up;
    }

    public int getProjectionMode()
    {
        return projectionMode;
    }

    public double getViewportXSize()
    {
        return viewportXSize;
    }

    public double getViewportYSize()
    {
        return viewportYSize;
    }

    /**
    @param u horizontal view plane coordinate, from -0.5 at the left edge of the
    viewport to 0.5 at its right edge
    @param v vertical view plane coordinate, from -0.5 at the bottom edge to 0.5
    at the top edge
    */
    private Ray generateRayFromViewPlane(double u, double v)
    {
        if ( projectionMode == Camera.PROJECTION_MODE_ORTHOGONAL ) {
            double fovFactor = viewportXSize / viewportYSize;
            double duScale = (-fovFactor) * (2 * u / orthogonalZoom);
            double dvScale = 2 * v / orthogonalZoom;
            Vector3Dd origin = new Vector3Dd(
                eyePosition.x() + left.x()*duScale + up.x()*dvScale,
                eyePosition.y() + left.y()*duScale + up.y()*dvScale,
                eyePosition.z() + left.z()*duScale + up.z()*dvScale);
            return new Ray(origin, front);
        }

        Vector3Dd direction = new Vector3Dd(
            rightWithScale.x()*u + upWithScale.x()*v + frontWithScale.x(),
            rightWithScale.y()*u + upWithScale.y()*v + frontWithScale.y(),
            rightWithScale.z()*u + upWithScale.z()*v + frontWithScale.z());

        return new Ray(eyePosition, direction);
    }

    /**
    Ray through the lower left corner of pixel (x, y), that is, the viewport
    position (x, y + 1): the ray `Camera.generateRay` used to give.
    In perspective projection the ray starts at the eye position and its
    direction is not normalized (its component along the viewing direction
    is 0.5); in orthogonal projection it starts on the plane of the eye and
    its direction is the viewing direction.
    */
    public Ray generateRay(int x, int y)
    {
        double u = ((double)x - viewportXSize/2.0) / viewportXSize;
        double v = ((viewportYSize - (double)y - 1) - viewportYSize/2.0) / viewportYSize;
        return generateRayFromViewPlane(u, v);
    }

    /**
    Ray through the viewport position (x, y), as `generateRay(int, int)`.
    For example, (i + 0.5, j + 0.5) is the center of pixel (i, j), and
    (i + r1, j + r2) with r1, r2 uniform in [0, 1) samples it.
    */
    public Ray generateRay(double x, double y)
    {
        double u = (x - viewportXSize/2.0) / viewportXSize;
        double v = ((viewportYSize - y) - viewportYSize/2.0) / viewportYSize;
        return generateRayFromViewPlane(u, v);
    }

    /**
    Perspective projection: direction from the eye through the viewport
    position (x, y), scaled so that its component along the viewing
    direction is 1, that is, the point of the plane perpendicular to the
    viewing direction at distance 1 from the eye, minus the eye position.
    It is generateRay(x, y).getDirection() up to that scale.
    */
    public Vector3Dd generateDirection(double x, double y)
    {
        double u = (x - viewportXSize/2.0) / viewportXSize;
        double v = ((viewportYSize - y) - viewportYSize/2.0) / viewportYSize;
        double depth = frontWithScale.length();
        return new Vector3Dd(
            (rightWithScale.x()*u + upWithScale.x()*v) / depth + front.x(),
            (rightWithScale.y()*u + upWithScale.y()*v) / depth + front.y(),
            (rightWithScale.z()*u + upWithScale.z()*v) / depth + front.z());
    }

    /**
    @return width of the image on the plane perpendicular to the viewing
    direction at distance 1 from the eye (perspective projection), or on the
    view plane (orthogonal projection). The area of a pixel on that plane is
    getViewPlaneWidth() * getViewPlaneHeight() / (viewport width * height).
    */
    public double getViewPlaneWidth()
    {
        if ( projectionMode == Camera.PROJECTION_MODE_ORTHOGONAL ) {
            return 2.0 * (viewportXSize / viewportYSize) / orthogonalZoom;
        }
        // The scaled frame spans the viewport at distance |frontWithScale|
        return rightWithScale.length() / frontWithScale.length();
    }

    /**
    @return height of the image on the plane of getViewPlaneWidth()
    */
    public double getViewPlaneHeight()
    {
        if ( projectionMode == Camera.PROJECTION_MODE_ORTHOGONAL ) {
            return 2.0 / orthogonalZoom;
        }
        return upWithScale.length() / frontWithScale.length();
    }

    /**
    Inverse of generateRay(double, double) in perspective projection: the
    viewport position that a ray from the eye with the given direction goes
    through.
    @param direction direction from the eye, of any non zero length
    @param outX its element 0 gets the viewport x of the position, set when
    the result is true
    @param outY its element 0 gets the viewport y of the position, set when
    the result is true
    @return false if the projection is orthogonal, or the direction does not
    point to the front of the eye, or it misses the viewport
    */
    public boolean projectDirection(Vector3Dd direction, double[] outX, double[] outY)
    {
        if ( projectionMode == Camera.PROJECTION_MODE_ORTHOGONAL ) {
            return false;
        }
        double depth = direction.dotProduct(frontWithScale);
        if ( depth <= 0.0 ) {
            return false;
        }

        // Point of the ray on the plane of the scaled frame, where the viewport
        // spans u, v in [-0.5, 0.5]
        Vector3Dd onPlane = direction.multiply(frontWithScale.dotProduct(frontWithScale) / depth);
        double u = onPlane.dotProduct(rightWithScale) / rightWithScale.dotProduct(rightWithScale);
        double v = onPlane.dotProduct(upWithScale) / upWithScale.dotProduct(upWithScale);
        if ( u < -0.5 || u > 0.5 || v < -0.5 || v > 0.5 ) {
            return false;
        }

        outX[0] = viewportXSize/2.0 + u * viewportXSize;
        outY[0] = viewportYSize/2.0 - v * viewportYSize;
        return true;
    }
}
