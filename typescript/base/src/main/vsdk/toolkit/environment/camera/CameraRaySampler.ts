import { Vector3Dd } from "../../common/linealAlgebra/Vector3Dd.js";
import { Ray } from "../geometry/element/Ray.js";
import { Camera } from "./Camera.js";
import { CameraSnapshot } from "./CameraSnapshot.js";

/**
Generates the rays of a camera model through positions of its viewport, and
maps directions back to viewport positions.

A sampler copies the camera state it needs when it is built (eye position,
viewing frame, the scaled frame of `Camera.updateVectors`, projection mode,
orthogonal zoom and viewport size), so it does not change when the camera
changes later, and it can be shared by workers that trace one image.

Viewport positions are continuous: x grows to the right from 0 to the
viewport width, y grows downwards from 0 at the top edge to the viewport
height, so the pixel (i, j) covers [i, i + 1] x [j, j + 1] and its center is
(i + 0.5, j + 0.5).

cpp overloads `generateRay(int x, int y)` and `generateRay(double x, double
y)`: TypeScript numbers cannot select an overload by the C++ `int` type, so
the integer pixel flavor keeps the name `generateRay` (the ray
`Camera.generateRay` used to give) and the continuous flavor is
`generateRayThroughPosition`.
*/
export class CameraRaySampler {
    private readonly eyePosition: Vector3Dd;
    private readonly front: Vector3Dd;
    private readonly left: Vector3Dd;
    private readonly up: Vector3Dd;
    private readonly frontWithScale: Vector3Dd;
    private readonly upWithScale: Vector3Dd;
    private readonly rightWithScale: Vector3Dd;
    private readonly projectionMode: number;
    private readonly orthogonalZoom: number;
    private readonly viewportXSize: number;
    private readonly viewportYSize: number;

    /**
    @param camera camera whose state is copied; its scaled frame is the one
    of its last `updateVectors()` call
    */
    public constructor(camera: Camera);
    public constructor(snapshot: CameraSnapshot);
    public constructor(source: Camera | CameraSnapshot) {
        if (source instanceof CameraSnapshot) {
            this.eyePosition = source.getEyePosition();
            this.front = source.getFront();
            this.left = source.getLeft();
            this.up = source.getUp();
            this.frontWithScale = source.getDir();
            this.upWithScale = source.getUpWithScale();
            this.rightWithScale = source.getRightWithScale();
            this.projectionMode = source.getProjectionMode();
            this.orthogonalZoom = source.getOrthogonalZoom();
            this.viewportXSize = source.getViewportXSize();
            this.viewportYSize = source.getViewportYSize();
            return;
        }
        this.eyePosition = source.getPosition();
        this.front = source.getFront();
        this.left = source.getLeft();
        this.up = source.getUp();
        this.frontWithScale = source.getFrontWithScale();
        this.upWithScale = source.getUpWithScale();
        this.rightWithScale = source.getRightWithScale();
        this.projectionMode = source.getProjectionMode();
        this.orthogonalZoom = source.getOrthogonalZoom();
        this.viewportXSize = source.getViewportXSize();
        this.viewportYSize = source.getViewportYSize();
    }

    /** @return origin of the perspective rays */
    public getEyePosition(): Vector3Dd {
        return this.eyePosition;
    }

    /** @return unit viewing direction */
    public getFront(): Vector3Dd {
        return this.front;
    }

    /** @return unit direction to the left of the image */
    public getLeft(): Vector3Dd {
        return this.left;
    }

    /** @return unit direction to the top of the image */
    public getUp(): Vector3Dd {
        return this.up;
    }

    public getProjectionMode(): number {
        return this.projectionMode;
    }

    public getViewportXSize(): number {
        return this.viewportXSize;
    }

    public getViewportYSize(): number {
        return this.viewportYSize;
    }

    /**
    @param u horizontal view plane coordinate, from -0.5 at the left edge of the
    viewport to 0.5 at its right edge
    @param v vertical view plane coordinate, from -0.5 at the bottom edge to 0.5
    at the top edge
    */
    private generateRayFromViewPlane(u: number, v: number): Ray {
        if (this.projectionMode === Camera.PROJECTION_MODE_ORTHOGONAL) {
            const fovFactor = this.viewportXSize / this.viewportYSize;
            const duScale = -fovFactor * ((2 * u) / this.orthogonalZoom);
            const dvScale = (2 * v) / this.orthogonalZoom;
            const origin = new Vector3Dd(
                this.eyePosition.x() + this.left.x() * duScale + this.up.x() * dvScale,
                this.eyePosition.y() + this.left.y() * duScale + this.up.y() * dvScale,
                this.eyePosition.z() + this.left.z() * duScale + this.up.z() * dvScale,
            );
            return new Ray(origin, this.front);
        }

        const direction = new Vector3Dd(
            this.rightWithScale.x() * u + this.upWithScale.x() * v + this.frontWithScale.x(),
            this.rightWithScale.y() * u + this.upWithScale.y() * v + this.frontWithScale.y(),
            this.rightWithScale.z() * u + this.upWithScale.z() * v + this.frontWithScale.z(),
        );

        return new Ray(this.eyePosition, direction);
    }

    /**
    cpp overload `generateRay(int x, int y)`: ray through the lower left
    corner of pixel (x, y), that is, the viewport position (x, y + 1): the ray
    `Camera.generateRay` used to give. In perspective projection the ray
    starts at the eye position and its direction is not normalized (its
    component along the viewing direction is 0.5); in orthogonal projection it
    starts on the plane of the eye and its direction is the viewing direction.
    @param x integer pixel column
    @param y integer pixel row
    */
    public generateRay(x: number, y: number): Ray {
        const u = (x - this.viewportXSize / 2.0) / this.viewportXSize;
        const v = (this.viewportYSize - y - 1 - this.viewportYSize / 2.0) / this.viewportYSize;
        return this.generateRayFromViewPlane(u, v);
    }

    /**
    cpp overload `generateRay(double x, double y)`: ray through the viewport
    position (x, y), as `generateRay`. For example, (i + 0.5, j + 0.5) is the
    center of pixel (i, j), and (i + r1, j + r2) with r1, r2 uniform in [0, 1)
    samples it.
    */
    public generateRayThroughPosition(x: number, y: number): Ray {
        const u = (x - this.viewportXSize / 2.0) / this.viewportXSize;
        const v = (this.viewportYSize - y - this.viewportYSize / 2.0) / this.viewportYSize;
        return this.generateRayFromViewPlane(u, v);
    }

    /**
    Perspective projection: direction from the eye through the viewport
    position (x, y), scaled so that its component along the viewing
    direction is 1, that is, the point of the plane perpendicular to the
    viewing direction at distance 1 from the eye, minus the eye position.
    It is generateRayThroughPosition(x, y).getDirection() up to that scale.
    */
    public generateDirection(x: number, y: number): Vector3Dd {
        const u = (x - this.viewportXSize / 2.0) / this.viewportXSize;
        const v = (this.viewportYSize - y - this.viewportYSize / 2.0) / this.viewportYSize;
        const depth = this.frontWithScale.length();
        return new Vector3Dd(
            (this.rightWithScale.x() * u + this.upWithScale.x() * v) / depth + this.front.x(),
            (this.rightWithScale.y() * u + this.upWithScale.y() * v) / depth + this.front.y(),
            (this.rightWithScale.z() * u + this.upWithScale.z() * v) / depth + this.front.z(),
        );
    }

    /**
    @return width of the image on the plane perpendicular to the viewing
    direction at distance 1 from the eye (perspective projection), or on the
    view plane (orthogonal projection). The area of a pixel on that plane is
    getViewPlaneWidth() * getViewPlaneHeight() / (viewport width * height).
    */
    public getViewPlaneWidth(): number {
        if (this.projectionMode === Camera.PROJECTION_MODE_ORTHOGONAL) {
            return (2.0 * (this.viewportXSize / this.viewportYSize)) / this.orthogonalZoom;
        }
        // The scaled frame spans the viewport at distance |frontWithScale|
        return this.rightWithScale.length() / this.frontWithScale.length();
    }

    /**
    @return height of the image on the plane of getViewPlaneWidth()
    */
    public getViewPlaneHeight(): number {
        if (this.projectionMode === Camera.PROJECTION_MODE_ORTHOGONAL) {
            return 2.0 / this.orthogonalZoom;
        }
        return this.upWithScale.length() / this.frontWithScale.length();
    }

    /**
    Inverse of generateRayThroughPosition in perspective projection: the
    viewport position that a ray from the eye with the given direction goes
    through. C++ output parameters `double *outX, double *outY` are single
    element arrays.
    @param direction direction from the eye, of any non zero length
    @param outX outX[0] receives the viewport x of the position, set when the
    result is true
    @param outY outY[0] receives the viewport y of the position, set when the
    result is true
    @return false if the projection is orthogonal, or the direction does not
    point to the front of the eye, or it misses the viewport
    */
    public projectDirection(direction: Vector3Dd, outX: number[], outY: number[]): boolean {
        if (this.projectionMode === Camera.PROJECTION_MODE_ORTHOGONAL) {
            return false;
        }
        const depth = direction.dotProduct(this.frontWithScale);
        if (depth <= 0.0) {
            return false;
        }

        // Point of the ray on the plane of the scaled frame, where the viewport
        // spans u, v in [-0.5, 0.5]
        const onPlane = direction.multiply(this.frontWithScale.dotProduct(this.frontWithScale) / depth);
        const u = onPlane.dotProduct(this.rightWithScale) / this.rightWithScale.dotProduct(this.rightWithScale);
        const v = onPlane.dotProduct(this.upWithScale) / this.upWithScale.dotProduct(this.upWithScale);
        if (u < -0.5 || u > 0.5 || v < -0.5 || v > 0.5) {
            return false;
        }

        outX[0] = this.viewportXSize / 2.0 + u * this.viewportXSize;
        outY[0] = this.viewportYSize / 2.0 - v * this.viewportYSize;
        return true;
    }
}
