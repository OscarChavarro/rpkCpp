import type { Matrix4x4d } from "../../../common/linealAlgebra/Matrix4x4d.js";
import type { Ray } from "../element/Ray.js";
import { Vector3Dd } from "../../../common/linealAlgebra/Vector3Dd.js";
import { GeometryBounds } from "../element/GeometryBounds.js";
import { RaySlabReciprocals } from "./RaySlabReciprocals.js";

/**
Axis aligned box `[min, max]`. Coordinates beyond `1e29` stand for an
unbounded box. The ray tests are the slab method of Kay and Kajiya (1986);
they, the point test and the operations that combine and measure boxes are
the hottest filters of a render.
*/
export class AxisAlignedBoundingBox {
    private min: Vector3Dd;
    private max: Vector3Dd;

    public constructor();
    public constructor(min: Vector3Dd, max: Vector3Dd);
    public constructor(min?: Vector3Dd, max?: Vector3Dd) {
        this.min = min ?? new Vector3Dd(0.0, 0.0, 0.0);
        this.max = max ?? new Vector3Dd(0.0, 0.0, 0.0);
    }

    public getMin(): Vector3Dd {
        return this.min;
    }

    public getMax(): Vector3Dd {
        return this.max;
    }

    public static unbounded(): AxisAlignedBoundingBox {
        const INF = 1e30;
        return new AxisAlignedBoundingBox(new Vector3Dd(-INF, -INF, -INF), new Vector3Dd(INF, INF, INF));
    }

    public static empty(): AxisAlignedBoundingBox {
        const INF = 1e30;
        return new AxisAlignedBoundingBox(new Vector3Dd(INF, INF, INF), new Vector3Dd(-INF, -INF, -INF));
    }

    public isUnbounded(): boolean {
        const THRESHOLD = 1e29;
        const min = this.min,
            max = this.max;
        return (
            min.x() <= -THRESHOLD ||
            max.x() >= THRESHOLD ||
            min.y() <= -THRESHOLD ||
            max.y() >= THRESHOLD ||
            min.z() <= -THRESHOLD ||
            max.z() >= THRESHOLD
        );
    }

    public enclosing(other: AxisAlignedBoundingBox): AxisAlignedBoundingBox {
        const min = this.min,
            max = this.max;
        return new AxisAlignedBoundingBox(
            new Vector3Dd(
                min.x() < other.min.x() ? min.x() : other.min.x(),
                min.y() < other.min.y() ? min.y() : other.min.y(),
                min.z() < other.min.z() ? min.z() : other.min.z(),
            ),
            new Vector3Dd(
                max.x() > other.max.x() ? max.x() : other.max.x(),
                max.y() > other.max.y() ? max.y() : other.max.y(),
                max.z() > other.max.z() ? max.z() : other.max.z(),
            ),
        );
    }

    public intersection(other: AxisAlignedBoundingBox): AxisAlignedBoundingBox {
        const min = this.min,
            max = this.max;
        return new AxisAlignedBoundingBox(
            new Vector3Dd(
                min.x() > other.min.x() ? min.x() : other.min.x(),
                min.y() > other.min.y() ? min.y() : other.min.y(),
                min.z() > other.min.z() ? min.z() : other.min.z(),
            ),
            new Vector3Dd(
                max.x() < other.max.x() ? max.x() : other.max.x(),
                max.y() < other.max.y() ? max.y() : other.max.y(),
                max.z() < other.max.z() ? max.z() : other.max.z(),
            ),
        );
    }

    public expandedBy(point: Vector3Dd): AxisAlignedBoundingBox {
        const min = this.min,
            max = this.max;
        return new AxisAlignedBoundingBox(
            new Vector3Dd(
                min.x() < point.x() ? min.x() : point.x(),
                min.y() < point.y() ? min.y() : point.y(),
                min.z() < point.z() ? min.z() : point.z(),
            ),
            new Vector3Dd(
                max.x() > point.x() ? max.x() : point.x(),
                max.y() > point.y() ? max.y() : point.y(),
                max.z() > point.z() ? max.z() : point.z(),
            ),
        );
    }

    /** Copy of the box grown on each axis by `fraction` of its extent on
    that axis, or by `minimumMargin` where that is larger. */
    public expandedByRelativeMargin(fraction: number, minimumMargin: number): AxisAlignedBoundingBox {
        const min = this.min,
            max = this.max;
        let dx = (max.x() - min.x()) * fraction;
        let dy = (max.y() - min.y()) * fraction;
        let dz = (max.z() - min.z()) * fraction;
        if (dx < minimumMargin) dx = minimumMargin;
        if (dy < minimumMargin) dy = minimumMargin;
        if (dz < minimumMargin) dz = minimumMargin;
        return new AxisAlignedBoundingBox(
            new Vector3Dd(min.x() - dx, min.y() - dy, min.z() - dz),
            new Vector3Dd(max.x() + dx, max.y() + dy, max.z() + dz),
        );
    }

    public centroid(): Vector3Dd {
        const min = this.min,
            max = this.max;
        return new Vector3Dd((min.x() + max.x()) * 0.5, (min.y() + max.y()) * 0.5, (min.z() + max.z()) * 0.5);
    }

    public extent(axis: number): number {
        if (axis === 0) return this.max.x() - this.min.x();
        if (axis === 1) return this.max.y() - this.min.y();
        return this.max.z() - this.min.z();
    }

    /** Largest of the three extents. */
    public maxExtent(): number {
        const dx = this.max.x() - this.min.x();
        const dy = this.max.y() - this.min.y();
        const dz = this.max.z() - this.min.z();
        return dx > dy ? (dx > dz ? dx : dz) : dy > dz ? dy : dz;
    }

    /** The eight corners, x varying fastest, then y, then z:
    `(min.x, min.y, min.z)`, `(max.x, min.y, min.z)`, `(min.x, max.y, min.z)`,
    ..., `(max.x, max.y, max.z)`. */
    public corners(out: Vector3Dd[]): void {
        const min = this.min,
            max = this.max;
        out[0] = new Vector3Dd(min.x(), min.y(), min.z());
        out[1] = new Vector3Dd(max.x(), min.y(), min.z());
        out[2] = new Vector3Dd(min.x(), max.y(), min.z());
        out[3] = new Vector3Dd(max.x(), max.y(), min.z());
        out[4] = new Vector3Dd(min.x(), min.y(), max.z());
        out[5] = new Vector3Dd(max.x(), min.y(), max.z());
        out[6] = new Vector3Dd(min.x(), max.y(), max.z());
        out[7] = new Vector3Dd(max.x(), max.y(), max.z());
    }

    /** True if the boxes share no point; boxes that only touch are not
    disjoint. */
    public isDisjointFrom(other: AxisAlignedBoundingBox): boolean {
        const min = this.min,
            max = this.max;
        return (
            min.x() > other.max.x() ||
            other.min.x() > max.x() ||
            min.y() > other.max.y() ||
            other.min.y() > max.y() ||
            min.z() > other.max.z() ||
            other.min.z() > max.z()
        );
    }

    /** True if the whole box lies on the back side of the plane
    `normal . p + distance = 0` (touching it counts as behind): the test of
    the corner farthest along `normal`, after F. Tampieri, "Fast Vertex
    Radiosity Update", Graphics Gems II, p 303. */
    public isBehindPlane(normal: Vector3Dd, distance: number): boolean {
        const farthest = new Vector3Dd(
            normal.x() > 0.0 ? this.max.x() : this.min.x(),
            normal.y() > 0.0 ? this.max.y() : this.min.y(),
            normal.z() > 0.0 ? this.max.z() : this.min.z(),
        );
        return normal.dotProduct(farthest) + distance <= 0.0;
    }

    /** World box around the eight corners of `[lo, hi]` transformed by
    `matrix` (column vectors, as `GeometryBounds.transformed`); without a
    matrix, the box `[lo, hi]` itself. */
    public static fromTransformedCorners(
        lo: Vector3Dd,
        hi: Vector3Dd,
        matrix: Matrix4x4d | null,
    ): AxisAlignedBoundingBox {
        const local = new GeometryBounds();
        if (!local.setFinite(lo, hi)) return AxisAlignedBoundingBox.unbounded();
        const result = matrix ? local.transformed(matrix) : local;
        if (result.getKind() !== GeometryBounds.Kind.Finite) return AxisAlignedBoundingBox.unbounded();
        return new AxisAlignedBoundingBox(result.getMinimum(), result.getMaximum());
    }

    /** Box of finite geometry bounds; any other kind (empty, unbounded,
    indeterminate, unsupported) gives the unbounded box, which is always
    conservative. */
    public static fromGeometryBounds(bounds: GeometryBounds): AxisAlignedBoundingBox {
        if (bounds.getKind() !== GeometryBounds.Kind.Finite) return AxisAlignedBoundingBox.unbounded();
        return new AxisAlignedBoundingBox(bounds.getMinimum(), bounds.getMaximum());
    }

    /** Slab test for ray parameters in [0, +inf); without `reciprocals` they
    are computed from the ray direction. */
    public intersectsRayForward(ray: Ray, reciprocals?: RaySlabReciprocals): boolean {
        if (reciprocals === undefined)
            return this.intersectsRayForward(ray, new RaySlabReciprocals(ray.getDirection()));
        const origin = ray.getOrigin();
        let tMin = 0.0;
        let tMax = 1e30;

        const updateAxis = (
            originCoord: number,
            invDir: number,
            degenerate: boolean,
            minCoord: number,
            maxCoord: number,
        ): boolean => {
            if (degenerate) {
                return originCoord >= minCoord && originCoord <= maxCoord;
            }
            let nearT = (minCoord - originCoord) * invDir;
            let farT = (maxCoord - originCoord) * invDir;
            if (nearT > farT) {
                const tmp = nearT;
                nearT = farT;
                farT = tmp;
            }
            tMin = nearT > tMin ? nearT : tMin;
            tMax = farT < tMax ? farT : tMax;
            return tMin <= tMax;
        };

        return (
            updateAxis(
                origin.x(),
                reciprocals.getInverseX(),
                reciprocals.isDegenerateX(),
                this.min.x(),
                this.max.x(),
            ) &&
            updateAxis(
                origin.y(),
                reciprocals.getInverseY(),
                reciprocals.isDegenerateY(),
                this.min.y(),
                this.max.y(),
            ) &&
            updateAxis(
                origin.z(),
                reciprocals.getInverseZ(),
                reciprocals.isDegenerateZ(),
                this.min.z(),
                this.max.z(),
            ) &&
            tMax >= 0.0
        );
    }

    /** Slab test for ray parameters in [0, maxT]. */
    public intersectsRayBefore(ray: Ray, maxT: number): boolean {
        const origin = ray.getOrigin();
        const direction = ray.getDirection();
        let tMin = 0.0;
        let tMax = maxT;

        const updateAxis = (
            originCoord: number,
            directionCoord: number,
            minCoord: number,
            maxCoord: number,
        ): boolean => {
            if (directionCoord > -1e-12 && directionCoord < 1e-12) {
                return originCoord >= minCoord && originCoord <= maxCoord;
            }
            const invDir = 1.0 / directionCoord;
            let nearT = (minCoord - originCoord) * invDir;
            let farT = (maxCoord - originCoord) * invDir;
            if (nearT > farT) {
                const tmp = nearT;
                nearT = farT;
                farT = tmp;
            }
            tMin = nearT > tMin ? nearT : tMin;
            tMax = farT < tMax ? farT : tMax;
            return tMin <= tMax;
        };

        return (
            updateAxis(origin.x(), direction.x(), this.min.x(), this.max.x()) &&
            updateAxis(origin.y(), direction.y(), this.min.y(), this.max.y()) &&
            updateAxis(origin.z(), direction.z(), this.min.z(), this.max.z()) &&
            tMax >= 0.0
        );
    }

    /** cpp private `clipAxisSlab`; `nearDistance` and `farDistance` are
    one-element in/out arrays. */
    private static clipAxisSlab(
        minimumBound: number,
        maximumBound: number,
        origin: number,
        direction: number,
        toleranceScale: number,
        nearDistance: number[],
        farDistance: number[],
    ): boolean {
        if (direction === 0.0) {
            return !(origin < minimumBound || origin > maximumBound);
        }
        const invDirection = 1.0 / direction;
        let entryDistance = (minimumBound - origin) * invDirection;
        let exitDistance = (maximumBound - origin) * invDirection;
        if (entryDistance > exitDistance) {
            const tmp = entryDistance;
            entryDistance = exitDistance;
            exitDistance = tmp;
        }
        if (exitDistance < nearDistance[0]!) {
            return false;
        }
        if (entryDistance > nearDistance[0]!) {
            nearDistance[0] = entryDistance;
        }
        if (exitDistance < farDistance[0]!) {
            farDistance[0] = exitDistance;
        }
        return nearDistance[0]! <= farDistance[0]! * toleranceScale;
    }

    /** Clips the ray parameter interval `[tMin[0], tMax[0]]` against the
    box, with the far end of each slab scaled by `1 + epsilon` as tolerance;
    a direction component that is exactly zero tests the origin coordinate
    against its slab instead. When the ray crosses all three slabs, `tMin[0]`
    and `tMax[0]` receive the clipped interval, and the result is true if
    that interval starts at the given `tMin[0]` and ends before the given
    `tMax[0]`, or starts after the given `tMin[0]` and before the given
    `tMax[0]`. Otherwise the result is false; a box that contains the whole
    interval gives false too, so callers use it for a segment whose start
    lies outside the box. */
    public clipRaySegment(ray: Ray, tMin: number[] | null, tMax: number[] | null, epsilon: number): boolean {
        if (tMin === null || tMax === null) {
            return false;
        }
        const minimumDistance = tMin[0]!;
        const maximumDistance = tMax[0]!;
        const nearDistance = [minimumDistance];
        const farDistance = [maximumDistance];
        const toleranceScale = 1.0 + epsilon;
        const origin = ray.getOrigin();
        const direction = ray.getDirection();

        if (
            !AxisAlignedBoundingBox.clipAxisSlab(
                this.min.x(),
                this.max.x(),
                origin.x(),
                direction.x(),
                toleranceScale,
                nearDistance,
                farDistance,
            ) ||
            !AxisAlignedBoundingBox.clipAxisSlab(
                this.min.y(),
                this.max.y(),
                origin.y(),
                direction.y(),
                toleranceScale,
                nearDistance,
                farDistance,
            ) ||
            !AxisAlignedBoundingBox.clipAxisSlab(
                this.min.z(),
                this.max.z(),
                origin.z(),
                direction.z(),
                toleranceScale,
                nearDistance,
                farDistance,
            )
        ) {
            return false;
        }

        tMin[0] = nearDistance[0]!;
        tMax[0] = farDistance[0]!;
        if (nearDistance[0]! === minimumDistance) {
            return farDistance[0]! < maximumDistance;
        }
        return nearDistance[0]! < maximumDistance;
    }

    public containsPointWithTolerance(point: Vector3Dd, tolerance: number): boolean {
        return (
            point.x() >= this.min.x() - tolerance &&
            point.x() <= this.max.x() + tolerance &&
            point.y() >= this.min.y() - tolerance &&
            point.y() <= this.max.y() + tolerance &&
            point.z() >= this.min.z() - tolerance &&
            point.z() <= this.max.z() + tolerance
        );
    }
}
