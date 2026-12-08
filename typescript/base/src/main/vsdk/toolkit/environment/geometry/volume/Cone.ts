import { Math as JavaMath } from "../../../../../java/lang/Math.js";
import { Double } from "../../../../../java/lang/Double.js";
import type { GeometryBounds } from "../element/GeometryBounds.js";
import { GeometryContainment } from "../element/GeometryContainment.js";
import { Matrix4x4d } from "../../../common/linealAlgebra/Matrix4x4d.js";
import { PolyhedralBoundedSolid } from "./polyhedralBoundedSolid/PolyhedralBoundedSolid.js";
import { PolyhedralBoundedSolidEulerConstructions } from "./polyhedralBoundedSolid/PolyhedralBoundedSolidEulerConstructions.js";
import { PolyhedralBoundedSolidEulerOperators } from "./polyhedralBoundedSolid/PolyhedralBoundedSolidEulerOperators.js";
import { PolyhedralBoundedSolidValidationEngine } from "./polyhedralBoundedSolid/PolyhedralBoundedSolidValidationEngine.js";
import type { Ray } from "../element/Ray.js";
import { RayBoundary } from "../element/RayBoundary.js";
import { RayCrossing } from "../element/RayCrossing.js";
import { RayCrossingKind } from "../element/RayCrossingKind.js";
import { RayCrossingQuery } from "../element/RayCrossingQuery.js";
import type { RayCrossingSink } from "../element/RayCrossingSink.js";
import { RayCrossingSupport } from "../element/RayCrossingSupport.js";
import { RayFirstHitStatus } from "../element/RayFirstHitStatus.js";
import { RayHit } from "../element/RayHit.js";
import { RaySolidBoundary } from "../element/RaySolidBoundary.js";
import type { RaySolidClassification } from "../element/RaySolidClassification.js";
import { RaySolidQueryStatus } from "../element/RaySolidQueryStatus.js";
import { Solid } from "./Solid.js";
import { Tube } from "./Tube.js";
import { VSDK } from "../../../common/VSDK.js";
import { Vector3Dd } from "../../../common/linealAlgebra/Vector3Dd.js";
import type { _PolyhedralBoundedSolidVertex } from "./polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidVertex.js";

//= References:                                                             =
//= [MANT1988] Mantyla Martti. "An Introduction To Solid Modeling",         =
//=     Computer Science Press, 1988.                                       =
//= [ROTH1982] Roth Scott D. "Ray Casting for Modeling Solids", Computer    =
//=     Graphics and Image Processing 18(2), 1982.                          =

/**
A cone along +Z with its base on the plane z = 0: a cylinder when both radii
are equal, a cone with its apex at one end when one radius is 0, and a
truncated cone otherwise.

Its three parts, the lateral surface (the side), the bottom disk and the top
disk, are present or not independently, as the parts of the VRML 97
`Cylinder` and `Cone` nodes. They are fixed at construction. A disk of radius
0 does not exist, whatever its flag. The cone is closed (a solid) when it has
its side and every disk of radius greater than 0; otherwise it is an open
surface:
  - rays only hit the parts that are present;
  - the classification of rays and points ([ROTH1982] CSG) is only defined
    for the closed cone, and reports `Unsupported` for an open one;
  - its boundary representation is an open lamina (see
    `exportToPolyhedralBoundedSolid`);
  - its bounds are those of the closed cone.
*/
export class Cone extends Solid {
    private static readonly serialVersionUID: number = 20060502;
    // Larger than any valid distance
    private static readonly NO_HIT: number = 1e308;

    private bottomRadius!: number; // Radius at the base
    private topRadius!: number; // Radius at the top
    private height!: number; // Height
    private withSide!: boolean;
    private withBottom!: boolean;
    private withTop!: boolean;

    /// Parts of the cone, to tag a hit
    private static readonly PART_NONE: number = 0;
    private static readonly PART_SIDE: number = 1;
    private static readonly PART_BOTTOM: number = 2;
    private static readonly PART_TOP: number = 3;

    private static readonly DEFAULT_CIRCUMFERENCE_DIVISIONS: number = 36;
    private static readonly DEFAULT_HEIGHT_DIVISIONS: number = 1;
    private static readonly MIN_CIRCUMFERENCE_DIVISIONS: number = 3;
    private static readonly MIN_HEIGHT_DIVISIONS: number = 1;

    /**
    A closed cone, with its side and both disks.
    */
    public constructor(bottomRadius: number, topRadius: number, height: number);
    public constructor(
        bottomRadius: number,
        topRadius: number,
        height: number,
        withSide: boolean,
        withBottom: boolean,
        withTop: boolean,
    );
    public constructor(...args: unknown[]) {
        super();
        if (args.length === 3) {
            this.construct0(args[0] as number, args[1] as number, args[2] as number);
        } else {
            this.construct1(
                args[0] as number,
                args[1] as number,
                args[2] as number,
                args[3] as boolean,
                args[4] as boolean,
                args[5] as boolean,
            );
        }
    }

    private construct0(bottomRadius: number, topRadius: number, height: number): void {
        this.construct1(bottomRadius, topRadius, height, true, true, true);
    }

    /**
    A cone with only the given parts.
    */
    private construct1(
        bottomRadius: number,
        topRadius: number,
        height: number,
        withSide: boolean,
        withBottom: boolean,
        withTop: boolean,
    ): void {
        this.bottomRadius = bottomRadius;
        this.topRadius = topRadius;
        this.height = height;
        this.withSide = withSide;
        this.withBottom = withBottom;
        this.withTop = withTop;
        this.getControlSpecifications().push("double;bottomRadius;(0, INFINITE)");
        this.getControlSpecifications().push("double;topRadius;[0, INFINITE)");
        this.getControlSpecifications().push("double;height;(0, INFINITE)");
    }

    public getBottomRadius(): number {
        return this.bottomRadius;
    }

    public getTopRadius(): number {
        return this.topRadius;
    }

    public getHeight(): number {
        return this.height;
    }

    public setBottomRadius(value: number): void {
        this.bottomRadius = value;
    }

    public setTopRadius(value: number): void {
        this.topRadius = value;
    }

    public setHeight(value: number): void {
        this.height = value;
    }

    public hasSide(): boolean {
        return this.withSide;
    }

    public hasBottom(): boolean {
        return this.withBottom;
    }

    public hasTop(): boolean {
        return this.withTop;
    }

    /**
    @return true when the cone has its side and every disk of radius greater
    than 0, so it bounds a volume
    */
    public isClosed(): boolean {
        return (
            this.withSide && (this.withBottom || !(this.bottomRadius > 0)) && (this.withTop || !(this.topRadius > 0))
        );
    }

    private hasValidParameters(): boolean {
        return (
            Double.isFinite(this.bottomRadius) &&
            Double.isFinite(this.topRadius) &&
            Double.isFinite(this.height) &&
            this.height > 0 &&
            this.bottomRadius >= 0 &&
            this.topRadius >= 0 &&
            (this.bottomRadius > 0 || this.topRadius > 0)
        );
    }

    /**
    Distance along the ray to the lateral surface, the points with
    x^2 + y^2 = radius(z)^2 and 0 <= z <= height, where the radius changes
    linearly from `bottomRadius` to `topRadius`. It includes the cylinder
    (constant radius), the cone (one radius is 0) and the truncated cone. A
    ray which starts inside the solid gets the point where it goes out.
    Only hits at distances greater than `afterT` count.
    @return `NO_HIT` when there is no intersection
    */
    private lateralSurfaceDistance(ray: Ray, afterT: number): number {
        let ox: number = ray.getOrigin().x();
        let oy: number = ray.getOrigin().y();
        let oz: number = ray.getOrigin().z();
        let dx: number = ray.getDirection().x();
        let dy: number = ray.getDirection().y();
        let dz: number = ray.getDirection().z();
        let slope: number = (this.topRadius - this.bottomRadius) / this.height;
        let radiusAtOrigin: number = this.bottomRadius + slope * oz;
        let radiusChange: number = slope * dz;

        // A*t^2 + 2*B*t + C = 0
        let A: number = VSDK.square(dx) + VSDK.square(dy) - VSDK.square(radiusChange);
        let B: number = dx * ox + dy * oy - radiusChange * radiusAtOrigin;
        let C: number = VSDK.square(ox) + VSDK.square(oy) - VSDK.square(radiusAtOrigin);
        let discriminant: number = VSDK.square(B) - A * C;
        if (!(discriminant >= 0)) {
            return Cone.NO_HIT;
        }

        // This form has no cancellation, and the second root is still right
        // when A is 0 (a ray parallel to a line of the surface)
        let root: number = JavaMath.sqrt(discriminant);
        let q: number = B > 0 ? -B - root : root - B;
        if (q === 0) {
            return Cone.NO_HIT;
        }
        let t0: number = A !== 0 ? q / A : Cone.NO_HIT;
        let t1: number = C / q;
        let nearT: number = JavaMath.min(t0, t1);
        let farT: number = JavaMath.max(t0, t1);
        if (this.isOnLateralSurface(oz, dz, nearT, afterT)) {
            return nearT;
        }
        return this.isOnLateralSurface(oz, dz, farT, afterT) ? farT : Cone.NO_HIT;
    }

    private isOnLateralSurface(oz: number, dz: number, t: number, afterT: number): boolean {
        if (!(t > afterT) || t >= Cone.NO_HIT) {
            return false;
        }
        let z: number = oz + dz * t;
        return z >= 0 && z <= this.height;
    }

    /**
    Distance along the ray to the disk of the given radius at height z, only
    if it is greater than `afterT`.
    @return `NO_HIT` when there is no intersection
    */
    private static capDistance(ray: Ray, z: number, radius: number, afterT: number): number {
        let dz: number = ray.getDirection().z();
        if (dz === 0 || !(radius > 0)) {
            return Cone.NO_HIT;
        }
        let t: number = (z - ray.getOrigin().z()) / dz;
        if (!(t > afterT)) {
            return Cone.NO_HIT;
        }
        let x: number = ray.getOrigin().x() + ray.getDirection().x() * t;
        let y: number = ray.getOrigin().y() + ray.getDirection().y() * t;
        return VSDK.square(x) + VSDK.square(y) <= VSDK.square(radius) ? t : Cone.NO_HIT;
    }

    /**
    Check the general interface contract in superclass method
    Geometry.doIntersectionFirstHit.
    @param inOutRay
    @return true if given ray intersects current Cone
    */

    /**
    First hit with a part of the cone that is present, strictly after
    `afterT`.
    @param part set to the part hit, in its first element
    */
    private firstSurfaceHit(ray: Ray, afterT: number, part: Int32Array): number {
        let lateralT: number = this.withSide ? this.lateralSurfaceDistance(ray, afterT) : Cone.NO_HIT;
        let bottomT: number = this.withBottom ? Cone.capDistance(ray, 0, this.bottomRadius, afterT) : Cone.NO_HIT;
        let topT: number = this.withTop ? Cone.capDistance(ray, this.height, this.topRadius, afterT) : Cone.NO_HIT;
        let t: number = lateralT;
        if (bottomT < t) {
            t = bottomT;
        }
        if (topT < t) {
            t = topT;
        }

        // On a tie the disks win, as their normal is exact
        if (t >= Cone.NO_HIT) {
            part[0] = Cone.PART_NONE;
        } else if (t === bottomT) {
            part[0] = Cone.PART_BOTTOM;
        } else if (t === topT) {
            part[0] = Cone.PART_TOP;
        } else {
            part[0] = Cone.PART_SIDE;
        }
        return t;
    }

    /**
    The normal always points out of the solid, also in the hits of the rays
    which start inside it.
    */
    public doIntersectionFirstHit(inOutRay: Ray): Ray | null;
    public override doIntersectionFirstHit(inOutRay: Ray, outHit: RayHit): boolean;
    public override doIntersectionFirstHit(inOutRay: Ray, outHit: RayHit | null): boolean;
    public override doIntersectionFirstHit(inOutRay: Ray, outHit?: RayHit | null): Ray | null | boolean {
        if (outHit === undefined) {
            let hit: RayHit = new RayHit();
            if (this.doIntersectionFirstHit(inOutRay, hit)) {
                return hit.getRay();
            }
            return null;
        }
        if (!(this.height > 0) || !(this.bottomRadius >= 0) || !(this.topRadius >= 0)) {
            return false;
        }

        let part: Int32Array = new Int32Array([Cone.PART_NONE]);
        let t: number = this.firstSurfaceHit(inOutRay, VSDK.EPSILON, part);

        if (t >= Cone.NO_HIT) {
            return false;
        }
        if (outHit === null) {
            return true;
        }
        if (!outHit.needsAnySurfaceData() && !outHit.shouldStoreRay()) {
            outHit.setHitDistance(t);
            return true;
        }
        outHit.setRay(inOutRay.withT(t));
        if (!outHit.needsAnySurfaceData()) {
            return true;
        }

        let x: number = inOutRay.getOrigin().x() + inOutRay.getDirection().x() * t;
        let y: number = inOutRay.getOrigin().y() + inOutRay.getDirection().y() * t;
        let z: number = inOutRay.getOrigin().z() + inOutRay.getDirection().z() * t;
        if (part[0] === Cone.PART_BOTTOM) {
            outHit.point = new Vector3Dd(x, y, 0);
            outHit.normal = new Vector3Dd(0, 0, -1);
        } else if (part[0] === Cone.PART_TOP) {
            outHit.point = new Vector3Dd(x, y, this.height);
            outHit.normal = new Vector3Dd(0, 0, 1);
        } else {
            let slope: number = (this.topRadius - this.bottomRadius) / this.height;
            outHit.point = new Vector3Dd(x, y, z);
            outHit.normal = new Vector3Dd(x, y, -slope * (this.bottomRadius + slope * z)).normalized();
        }
        outHit.tangent = new Vector3Dd(0, 0, 0);
        outHit.u = 0;
        outHit.v = 0;
        outHit.material = null;
        outHit.texture = null;
        outHit.normalMap = null;
        return true;
    }

    /**
    Check the general interface contract in superclass method
    Geometry.doExtraInformation.
    @param inRay
    @param inT
    @param outData
    */
    public override doExtraInformation(inRay: Ray, inT: number, outData: RayHit): void {
        let hit: RayHit = new RayHit();
        if (this.doIntersectionFirstHit(inRay.withT(Double.MAX_VALUE), hit)) {
            outData.clone(hit);
        }
    }

    /**
    Check the general interface contract in superclass method
    Geometry.doContainmentTest. The cone (or truncated cone, or cylinder)
    has its axis along Z, its base of radius `bottomRadius` at z = 0 and its
    top of radius `topRadius` at z = `height`. The distance to the side is
    measured perpendicular to the side, so the tolerance is the same for the
    side and for the caps. An open cone has no interior: a point within
    the tolerance of a part that is present is `LIMIT`, and any other point
    `OUTSIDE`.
    @param p point to classify, in the space of the cone
    @param distanceTolerance distance to the surface of the cone under which
    the point is classified as `LIMIT`
    @return INSIDE, OUTSIDE or LIMIT constant value
    */
    public override doContainmentTest(p: Vector3Dd, distanceTolerance: number): number {
        if (this.height <= 0) {
            return Cone.OUTSIDE;
        }
        let z: number = p.z();
        let radialDistance: number = JavaMath.sqrt(p.x() * p.x() + p.y() * p.y());
        let radiusAtZ: number = this.bottomRadius + (this.topRadius - this.bottomRadius) * (z / this.height);
        let radiusChange: number = this.bottomRadius - this.topRadius;
        let sideCosine: number = this.height / JavaMath.sqrt(this.height * this.height + radiusChange * radiusChange);
        let sideDistance: number = (radialDistance - radiusAtZ) * sideCosine;

        if (!this.isClosed()) {
            let nearSide: boolean =
                this.withSide &&
                z >= -distanceTolerance &&
                z <= this.height + distanceTolerance &&
                JavaMath.abs(sideDistance) <= distanceTolerance;
            let nearBottom: boolean =
                this.withBottom &&
                this.bottomRadius > 0 &&
                JavaMath.abs(z) <= distanceTolerance &&
                radialDistance <= this.bottomRadius + distanceTolerance;
            let nearTop: boolean =
                this.withTop &&
                this.topRadius > 0 &&
                JavaMath.abs(z - this.height) <= distanceTolerance &&
                radialDistance <= this.topRadius + distanceTolerance;
            return nearSide || nearBottom || nearTop ? Cone.LIMIT : Cone.OUTSIDE;
        }
        if (z < -distanceTolerance || z > this.height + distanceTolerance || sideDistance > distanceTolerance) {
            return Cone.OUTSIDE;
        }
        if (z > distanceTolerance && z < this.height - distanceTolerance && sideDistance < -distanceTolerance) {
            return Cone.INSIDE;
        }
        return Cone.LIMIT;
    }

    //= Ray crossing and classification interface ========================

    /**
    Point and normal of the hit at `t` on the given part, marked as
    available in `hit`.
    */
    private fillSurfaceData(ray: Ray, t: number, part: number, hit: RayHit): void {
        hit.beginDetailEvaluation();
        let p: Vector3Dd = ray.getOrigin().add(ray.getDirection().multiply(t));
        let normal: Vector3Dd;
        if (part === Cone.PART_BOTTOM) {
            p = new Vector3Dd(p.x(), p.y(), 0);
            normal = new Vector3Dd(0, 0, -1);
        } else if (part === Cone.PART_TOP) {
            p = new Vector3Dd(p.x(), p.y(), this.height);
            normal = new Vector3Dd(0, 0, 1);
        } else {
            let slope: number = (this.topRadius - this.bottomRadius) / this.height;
            normal = new Vector3Dd(p.x(), p.y(), -slope * (this.bottomRadius + slope * p.z()));
        }
        if (hit.needsPoint()) {
            hit.point = p;
            hit.markDetailAvailable(RayHit.DETAIL_POINT);
        }
        // The apex has no normal
        if (hit.needsNormal() && normal.length() > 0) {
            hit.normal = normal.normalized();
            hit.markDetailAvailable(RayHit.DETAIL_NORMAL);
        }
    }

    /**
    @return the reason when the query cannot be answered, null otherwise
    */
    private validateQuery(ray: Ray, query: RayCrossingQuery): RayFirstHitStatus | null {
        if (
            Double.isNaN(query.minT) ||
            Double.isNaN(query.maxT) ||
            query.minT > query.maxT ||
            !Double.isFinite(query.minimumChordSquared) ||
            query.minimumChordSquared < 0 ||
            Double.isNaN(query.minimumExteriorApproach)
        ) {
            return RayFirstHitStatus.InvalidInput;
        }
        if (query.minimumChordSquared !== 0 || query.minimumExteriorApproach !== Double.NEGATIVE_INFINITY) {
            return RayFirstHitStatus.Unsupported;
        }
        let o: Vector3Dd = ray.getOrigin();
        let d: Vector3Dd = ray.getDirection();
        if (
            !Double.isFinite(o.x()) ||
            !Double.isFinite(o.y()) ||
            !Double.isFinite(o.z()) ||
            !Double.isFinite(d.x()) ||
            !Double.isFinite(d.y()) ||
            !Double.isFinite(d.z()) ||
            (d.x() === 0 && d.y() === 0 && d.z() === 0) ||
            !this.hasValidParameters()
        ) {
            return RayFirstHitStatus.InvalidInput;
        }
        return null;
    }

    /**
    Interval of the parameter of the line of the ray inside the closed cone
    (a convex set, so there is at most one).
    @param interval receives the start and the end
    @return false when the line misses the cone
    */
    private interiorInterval(ray: Ray, interval: Float64Array): boolean {
        const infinity: number = Double.POSITIVE_INFINITY;
        let ox: number = ray.getOrigin().x();
        let oy: number = ray.getOrigin().y();
        let oz: number = ray.getOrigin().z();
        let dx: number = ray.getDirection().x();
        let dy: number = ray.getDirection().y();
        let dz: number = ray.getDirection().z();

        // Slab 0 <= z <= height
        let slabStart: number = -infinity;
        let slabEnd: number = infinity;
        if (dz === 0) {
            if (oz < 0 || oz > this.height) {
                return false;
            }
        } else {
            let t0: number = -oz / dz;
            let t1: number = (this.height - oz) / dz;
            slabStart = t0 < t1 ? t0 : t1;
            slabEnd = t0 < t1 ? t1 : t0;
        }

        // Inside the quadric of the side: A*t^2 + 2*B*t + C <= 0. Between both
        // caps the radius is not negative, so only the nappe of the cone is there
        let slope: number = (this.topRadius - this.bottomRadius) / this.height;
        let radiusAtOrigin: number = this.bottomRadius + slope * oz;
        let radiusChange: number = slope * dz;
        let A: number = VSDK.square(dx) + VSDK.square(dy) - VSDK.square(radiusChange);
        let B: number = dx * ox + dy * oy - radiusChange * radiusAtOrigin;
        let C: number = VSDK.square(ox) + VSDK.square(oy) - VSDK.square(radiusAtOrigin);
        let pieces: Float64Array[] = Array.from({ length: 2 }, () => new Float64Array(2));
        let count: number = 1;
        pieces[0]![0] = -infinity;
        pieces[0]![1] = infinity;
        if (A === 0) {
            if (B === 0) {
                if (C > 0) {
                    return false;
                }
            } else if (B > 0) {
                pieces[0]![1] = -C / (2 * B);
            } else {
                pieces[0]![0] = -C / (2 * B);
            }
        } else {
            let discriminant: number = VSDK.square(B) - A * C;
            if (!(discriminant >= 0)) {
                if (A > 0) {
                    return false;
                }
            } else {
                let root: number = JavaMath.sqrt(discriminant);
                let q: number = B > 0 ? -B - root : root - B;
                let r0: number = q / A;
                let r1: number = q !== 0 ? C / q : r0;
                let low: number = r0 < r1 ? r0 : r1;
                let high: number = r0 < r1 ? r1 : r0;
                if (A > 0) {
                    pieces[0]![0] = low;
                    pieces[0]![1] = high;
                } else {
                    pieces[0]![1] = low;
                    pieces[1]![0] = high;
                    pieces[1]![1] = infinity;
                    count = 2;
                }
            }
        }

        // The cone is convex: of the two pieces outside a steep line's roots,
        // only one keeps a length inside the slab
        let found: boolean = false;
        for (let i: number = 0; i < count; i++) {
            let start: number = pieces[i]![0]! > slabStart ? pieces[i]![0]! : slabStart;
            let end: number = pieces[i]![1]! < slabEnd ? pieces[i]![1]! : slabEnd;
            if (!(start <= end)) {
                continue;
            }
            if (!found || end - start > interval[1]! - interval[0]!) {
                interval[0] = start;
                interval[1] = end;
                found = true;
            }
        }
        return found;
    }

    /**
    Parameters of the hits of the line of the ray with the parts that are
    present, sorted and without repetitions.
    @param hits receives them, with room for 4
    @return how many there are, at most 4
    */
    private surfaceHits(ray: Ray, hits: Float64Array): number {
        const infinity: number = Double.POSITIVE_INFINITY;
        let oz: number = ray.getOrigin().z();
        let dz: number = ray.getDirection().z();
        let count: number = 0;

        if (this.withSide) {
            let ox: number = ray.getOrigin().x();
            let oy: number = ray.getOrigin().y();
            let dx: number = ray.getDirection().x();
            let dy: number = ray.getDirection().y();
            let slope: number = (this.topRadius - this.bottomRadius) / this.height;
            let radiusAtOrigin: number = this.bottomRadius + slope * oz;
            let radiusChange: number = slope * dz;
            let A: number = VSDK.square(dx) + VSDK.square(dy) - VSDK.square(radiusChange);
            let B: number = dx * ox + dy * oy - radiusChange * radiusAtOrigin;
            let C: number = VSDK.square(ox) + VSDK.square(oy) - VSDK.square(radiusAtOrigin);
            let roots: Float64Array = new Float64Array(2);
            let rootCount: number = 0;
            if (A === 0) {
                if (B !== 0) {
                    roots[rootCount++] = -C / (2 * B);
                }
            } else {
                let discriminant: number = VSDK.square(B) - A * C;
                if (discriminant >= 0) {
                    let root: number = JavaMath.sqrt(discriminant);
                    let q: number = B > 0 ? -B - root : root - B;
                    roots[rootCount++] = q / A;
                    if (q !== 0) {
                        roots[rootCount++] = C / q;
                    }
                }
            }
            for (let i: number = 0; i < rootCount; i++) {
                let z: number = oz + dz * roots[i]!;
                if (z >= 0 && z <= this.height && roots[i]! > -infinity && roots[i]! < infinity) {
                    hits[count++] = roots[i]!;
                }
            }
        }
        let caps: Float64Array[] = [
            new Float64Array([this.withBottom ? 1.0 : 0.0, 0.0, this.bottomRadius]),
            new Float64Array([this.withTop ? 1.0 : 0.0, this.height, this.topRadius]),
        ];
        for (let i: number = 0; i < 2; i++) {
            if (caps[i]![0] === 0 || dz === 0 || !(caps[i]![2]! > 0)) {
                continue;
            }
            let t: number = (caps[i]![1]! - oz) / dz;
            let x: number = ray.getOrigin().x() + ray.getDirection().x() * t;
            let y: number = ray.getOrigin().y() + ray.getDirection().y() * t;
            if (VSDK.square(x) + VSDK.square(y) <= VSDK.square(caps[i]![2]!)) {
                hits[count++] = t;
            }
        }

        // Insertion sort, dropping repeated parameters (a rim hit twice)
        let unique: number = 0;
        for (let i: number = 0; i < count; i++) {
            let t: number = hits[i]!;
            let j: number = unique;
            let repeated: boolean = false;
            for (let k: number = 0; k < unique; k++) {
                if (hits[k] === t) {
                    repeated = true;
                }
            }
            if (repeated) {
                continue;
            }
            while (j > 0 && hits[j - 1]! > t) {
                hits[j] = hits[j - 1]!;
                j--;
            }
            hits[j] = t;
            unique++;
        }
        return unique;
    }

    /**
    The crossings of the closed cone enter and leave its interior; those of
    an open cone are `Tangent`, as it has no interior.
    */
    public override emitRayCrossings(ray: Ray, query: RayCrossingQuery, sink: RayCrossingSink): RayCrossingSupport {
        let invalid: RayFirstHitStatus | null = this.validateQuery(ray, query);
        if (invalid !== null) {
            return invalid === RayFirstHitStatus.Unsupported
                ? RayCrossingSupport.Unsupported
                : RayCrossingSupport.InvalidInput;
        }
        if (this.isClosed()) {
            let interval: Float64Array = new Float64Array([0, 0]);
            if (!this.interiorInterval(ray, interval)) {
                return RayCrossingSupport.Supported;
            }
            let start: number = interval[0]!;
            let end: number = interval[1]!;
            if (!Double.isFinite(start) || !Double.isFinite(end)) {
                return RayCrossingSupport.Indeterminate;
            }
            if (start === end) {
                if (start >= query.minT && start <= query.maxT) {
                    sink.crossing(new RayCrossing(start, this, RayCrossingKind.Tangent));
                }
                return RayCrossingSupport.Supported;
            }
            if (start >= query.minT && start <= query.maxT) {
                sink.crossing(new RayCrossing(start, this, RayCrossingKind.Entering));
            }
            if (end >= query.minT && end <= query.maxT) {
                sink.crossing(new RayCrossing(end, this, RayCrossingKind.Leaving));
            }
            return RayCrossingSupport.Supported;
        }

        let hits: Float64Array = new Float64Array(4);
        let count: number = this.surfaceHits(ray, hits);
        for (let i: number = 0; i < count; i++) {
            if (!Double.isFinite(hits[i]!)) {
                return RayCrossingSupport.Indeterminate;
            }
        }
        for (let i: number = 0; i < count; i++) {
            if (hits[i]! >= query.minT && hits[i]! <= query.maxT) {
                sink.crossing(new RayCrossing(hits[i]!, this, RayCrossingKind.Tangent));
            }
        }
        return RayCrossingSupport.Supported;
    }

    public override queryFirstHit(
        ray: Ray,
        query: RayCrossingQuery,
        result: RayHit | null,
        boundary: RayBoundary | null = null,
    ): RayFirstHitStatus {
        if (result !== null) {
            result.clear();
        }
        if (boundary !== null) {
            boundary.assign(new RayBoundary());
        }
        let invalid: RayFirstHitStatus | null = this.validateQuery(ray, query);
        if (invalid !== null) {
            return invalid;
        }

        // The first hit at or after minT: searched strictly after the
        // parameter just below minT
        let part: Int32Array = new Int32Array([Cone.PART_NONE]);
        let t: number = this.firstSurfaceHit(ray, JavaMath.nextAfter(query.minT, Double.NEGATIVE_INFINITY), part);
        if (t >= Cone.NO_HIT || t > query.maxT) {
            return RayFirstHitStatus.Miss;
        }
        if (boundary !== null) {
            boundary.assign(new RayBoundary(t, this));
        }
        if (result !== null) {
            result.setHitDistance(t);
            if (result.shouldStoreRay()) {
                result.setRay(ray.withT(t));
            }
            if (result.needsAnySurfaceData()) {
                this.fillSurfaceData(ray, t, part[0]!, result);
            }
        }
        return RayFirstHitStatus.Hit;
    }

    public override querySurfaceDetail(ray: Ray, boundary: RayBoundary, hit: RayHit): RayFirstHitStatus {
        if (hit !== null) {
            hit.clear();
        }
        if (hit === null || boundary.geometry !== this || !Double.isFinite(boundary.t)) {
            return RayFirstHitStatus.InvalidInput;
        }
        if (boundary.getInstanceCount() !== 0) {
            return RayFirstHitStatus.Unsupported;
        }
        let invalid: RayFirstHitStatus | null = this.validateQuery(ray, new RayCrossingQuery(boundary.t, boundary.t));
        if (invalid !== null) {
            return invalid;
        }
        let part: Int32Array = new Int32Array([Cone.PART_NONE]);
        let t: number = this.firstSurfaceHit(ray, JavaMath.nextAfter(boundary.t, Double.NEGATIVE_INFINITY), part);
        if (t !== boundary.t) {
            return RayFirstHitStatus.Miss;
        }
        hit.setHitDistance(t);
        if (hit.shouldStoreRay()) {
            hit.setRay(ray.withT(t));
        }
        this.fillSurfaceData(ray, t, part[0]!, hit);
        if (
            boundary.normalReversed &&
            hit.needsNormal() &&
            (hit.getAvailableDetailMask() & RayHit.DETAIL_NORMAL) !== 0
        ) {
            hit.normal = hit.normal.multiply(-1);
        }
        return RayFirstHitStatus.Hit;
    }

    /**
    Classifies the ray against the interior of the closed cone, following
    the contract of `Geometry.classifyRay`. An open cone reports
    `Unsupported`.
    */
    public override classifyRay(
        ray: Ray,
        query: RayCrossingQuery,
        result: RaySolidClassification,
    ): RaySolidQueryStatus {
        result.clear();
        if (query.minT >= query.maxT) {
            return RaySolidQueryStatus.InvalidInput;
        }
        let invalid: RayFirstHitStatus | null = this.validateQuery(ray, query);
        if (invalid !== null) {
            return invalid === RayFirstHitStatus.Unsupported
                ? RaySolidQueryStatus.Unsupported
                : RaySolidQueryStatus.InvalidInput;
        }
        // An open cone bounds no volume: no interior is guessed
        if (!this.isClosed()) {
            return RaySolidQueryStatus.Unsupported;
        }

        let interval: Float64Array = new Float64Array([0, 0]);
        // A line that only touches the cone has no interior along it
        let crosses: boolean = this.interiorInterval(ray, interval) && interval[0]! < interval[1]!;
        let start: number = interval[0]!;
        let end: number = interval[1]!;
        if (crosses && (!Double.isFinite(start) || !Double.isFinite(end))) {
            return RaySolidQueryStatus.Indeterminate;
        }
        result.insideSegments.add(crosses && query.minT > start && query.minT <= end);
        if (crosses && start >= query.minT && start <= query.maxT) {
            result.boundaries.add(new RaySolidBoundary(start, this));
            result.insideSegments.add(true);
        }
        if (crosses && end >= query.minT && end <= query.maxT) {
            result.boundaries.add(new RaySolidBoundary(end, this));
            result.insideSegments.add(false);
        }
        return RaySolidQueryStatus.Supported;
    }

    /**
    `Inside`, `Boundary` or `Outside` for the closed cone (see
    `doContainmentTest`); `Unsupported` for an open one.
    */
    public override classifyPoint(p: Vector3Dd, distanceTolerance: number): GeometryContainment {
        if (
            !Double.isFinite(distanceTolerance) ||
            distanceTolerance < 0 ||
            !Double.isFinite(p.x()) ||
            !Double.isFinite(p.y()) ||
            !Double.isFinite(p.z()) ||
            !this.hasValidParameters()
        ) {
            return GeometryContainment.InvalidInput;
        }
        if (!this.isClosed()) {
            return GeometryContainment.Unsupported;
        }
        let c: number = this.doContainmentTest(p, distanceTolerance);
        if (c === Cone.INSIDE) {
            return GeometryContainment.Inside;
        }
        if (c === Cone.LIMIT) {
            return GeometryContainment.Boundary;
        }
        return GeometryContainment.Outside;
    }

    /**
    @return a new 6 valued double array containing the coordinates of a min-max
    bounding box for current geometry.
    */
    /** Finite solid bounds: |x|,|y| <= max radius and 0 <= z <= height. */
    public override getBounds(result: GeometryBounds): void {
        const r: number = this.bottomRadius > this.topRadius ? this.bottomRadius : this.topRadius;
        if (
            !Double.isFinite(r) ||
            !Double.isFinite(this.height) ||
            this.height <= 0 ||
            this.bottomRadius < 0 ||
            this.topRadius < 0
        ) {
            result.setIndeterminate();
            return;
        }
        result.setFinite(new Vector3Dd(-r, -r, 0), new Vector3Dd(r, r, this.height));
    }

    public override getMinMax(): Float64Array {
        // TODO!
        let minmax: Float64Array = new Float64Array(6);

        let r: number = JavaMath.max(this.bottomRadius, this.topRadius);

        minmax[0] = -r;
        minmax[1] = -r;
        minmax[2] = 0;
        minmax[3] = r;
        minmax[4] = r;
        minmax[5] = this.height;

        return minmax;
    }

    /**
    @return a new boundary representation of the cone with the default
    divisions
    */
    public override exportToPolyhedralBoundedSolid(): PolyhedralBoundedSolid;

    /**
    Boundary representation of the parts of the cone (see the three
    parameter version, with `withCaps` true: the C++ default argument).
    @param circumferenceDivisions sides of the cone base (at least 3)
    @param heightDivisions vertical subdivisions (at least 1)
    @return a new boundary representation of the cone
    */
    public override exportToPolyhedralBoundedSolid(
        circumferenceDivisions: number,
        heightDivisions: number,
    ): PolyhedralBoundedSolid;

    /**
    Boundary representation of the parts of the cone (a cylinder when both
    radii are equal), with its base on the plane z = 0 and its axis on +Z.
    The rings of vertices start at +X and go counterclockwise seen from +Z.
    `withCaps` false leaves out both disks, whatever the flags of the cone.

    A closed cone (see `isClosed`) gives the closed solid: the lateral
    surface plus the disks of the radii which are not zero.

    An open cone gives a lamina: a valid boundary representation that
    encloses no volume, made of two sheets of coincident faces of opposite
    orientation. Sheets are joined where a part ends without a neighbour:
      - Side and one disk (both radii not zero): a cup. A circular lamina at
        the end without disk is swept twice to the other end, by its face
        that looks there (the outer sheet: outer side and outer disk) and
        then by its other face (the inner sheet), [MANT1988] 12.3.1. It has
        the topology of a sphere.
      - Disks without side: one circular lamina ([MANT1988] 12.2) per disk,
        each one a shell of its own. Face 1 of each one looks at +Z, face 2
        at -Z.
      - No part: an empty solid, without faces.
      - The side alone, below.

    The lamina of the side alone is the lateral
    surface, an open curved surface without caps: a lamina
    ([MANT1988] 12.2, generalized from the planar circular lamina) with two
    coincident sides of opposite orientation, so it encloses no volume.
      - When both radii are not zero (cylinder or frustum) the lamina is
        built from a washer (`Tube.createWasherLamina`) whose inner ring is
        moved to z = height with the top radius, and both of its faces are
        split into the planar quadrilaterals between the two rings (a
        `lmekr` joins both loops of each face and `smef` splits it). The
        lamina has the topology of a torus (genus 1). Faces 1 and
        3 to `circumferenceDivisions` + 1 are the outer side (normals away
        from the axis); faces 2 and `circumferenceDivisions` + 2 to
        2 * `circumferenceDivisions` are the inner side.
      - When one radius is zero (cone with apex) it is a circular lamina
        whose two faces are split into triangle fans, each one towards its
        own apex vertex (both at the same point), so the lamina has the
        topology of a sphere. Face 1 and faces 3 to
        `circumferenceDivisions` + 1 are the outer side; face 2 and the
        rest are the inner side.
        When the zero radius is the bottom one the sides are exchanged.
    The open lamina has a single band of faces along the axis:
    `heightDivisions` is not used.

    @param circumferenceDivisions sides of the cone base (at least 3)
    @param heightDivisions vertical subdivisions of the closed solid (at
    least 1)
    @param withCaps true for the parts of the cone, false for its side only
    @return a new boundary representation of the cone
    */
    public override exportToPolyhedralBoundedSolid(
        circumferenceDivisions: number,
        heightDivisions: number,
        withCaps: boolean,
    ): PolyhedralBoundedSolid;
    public override exportToPolyhedralBoundedSolid(
        circumferenceDivisions: number = Cone.DEFAULT_CIRCUMFERENCE_DIVISIONS,
        heightDivisions: number = Cone.DEFAULT_HEIGHT_DIVISIONS,
        withCaps: boolean = true,
    ): PolyhedralBoundedSolid {
        let normalizedCircumferenceDivisions: number =
            circumferenceDivisions > Cone.MIN_CIRCUMFERENCE_DIVISIONS
                ? circumferenceDivisions
                : Cone.MIN_CIRCUMFERENCE_DIVISIONS;
        let normalizedHeightDivisions: number =
            heightDivisions > Cone.MIN_HEIGHT_DIVISIONS ? heightDivisions : Cone.MIN_HEIGHT_DIVISIONS;

        let bottomDisk: boolean = withCaps && this.withBottom && this.bottomRadius > VSDK.EPSILON;
        let topDisk: boolean = withCaps && this.withTop && this.topRadius > VSDK.EPSILON;

        if (!this.withSide) {
            return this.buildDiskLaminae(normalizedCircumferenceDivisions, bottomDisk, topDisk);
        }
        if ((bottomDisk || this.bottomRadius <= VSDK.EPSILON) && (topDisk || this.topRadius <= VSDK.EPSILON)) {
            return this.buildPolyhedralBoundedSolid(normalizedCircumferenceDivisions, normalizedHeightDivisions);
        }
        if (!bottomDisk && !topDisk) {
            return this.buildOpenLamina(normalizedCircumferenceDivisions);
        }
        return this.buildCupLamina(normalizedCircumferenceDivisions, bottomDisk);
    }

    /**
    Splits face `faceId`, a single loop polygon, into a fan of triangles
    towards a new vertex at (0, 0, `apexZ`); the face keeps one of the
    triangles.
    */
    private static closeFaceToApex(solid: PolyhedralBoundedSolid, faceId: number, apexZ: number): void {
        Tube.splitFaceIntoFan(solid, faceId, new Vector3Dd(0.0, 0.0, apexZ));
    }

    /**
    Current implementation of the cylinder follows the idea suggested on
    section [MANT1988].12.3.1 and program [MANT1988].12.4, where the
    cylinder is built upon a circular lamina base and an extrusion
    (translational sweep) operation. The cone case is done manually.
    */
    private buildPolyhedralBoundedSolid(nsides: number, heightDivisions: number): PolyhedralBoundedSolid {
        let apexIsBelow: boolean = this.bottomRadius <= VSDK.EPSILON;
        let apexIsAbove: boolean = this.topRadius <= VSDK.EPSILON;
        let hasApex: boolean = apexIsBelow !== apexIsAbove;
        // The only disk of a cone with its apex below is the one at the top
        let diskRadius: number = hasApex && apexIsBelow ? this.topRadius : this.bottomRadius;
        let diskZ: number = hasApex && apexIsBelow ? this.height : 0.0;
        let solid: PolyhedralBoundedSolid;
        let T: Matrix4x4d, S: Matrix4x4d, M: Matrix4x4d;

        solid = PolyhedralBoundedSolidEulerConstructions.createCircularLamina(0.0, 0.0, diskRadius, diskZ, nsides);

        if (this.topRadius > VSDK.EPSILON && this.bottomRadius > VSDK.EPSILON) {
            let prevRadius: number = this.bottomRadius;
            let zStep: number = this.height / heightDivisions;
            let i: number;
            for (i = 1; i <= heightDivisions; i++) {
                let nextRadius: number =
                    this.bottomRadius + (this.topRadius - this.bottomRadius) * (i / heightDivisions);
                let f: number = nextRadius / prevRadius;
                T = new Matrix4x4d();
                T = T.translation(0.0, 0.0, zStep);
                S = new Matrix4x4d();
                S = S.scale(f, f, 1.0);
                M = T.multiply(S);
                PolyhedralBoundedSolidEulerConstructions.translationalSweepExtrudeFacePlanar(
                    solid,
                    solid.findFace(1),
                    M,
                );
                prevRadius = nextRadius;
            }
        } else if (hasApex) {
            // Cone case, with optional vertical subdivisions. Face 1
            // of the disk looks at +Z and face 2 at -Z.
            let apexFace: number = apexIsBelow ? 2 : 1;
            let prevRadius: number = diskRadius;
            let zStep: number = (apexIsBelow ? -this.height : this.height) / heightDivisions;
            let i: number;
            for (i = 1; i < heightDivisions; i++) {
                let nextRadius: number = diskRadius * (1.0 - i / heightDivisions);
                let f: number = nextRadius / prevRadius;
                T = new Matrix4x4d();
                T = T.translation(0.0, 0.0, zStep);
                S = new Matrix4x4d();
                S = S.scale(f, f, 1.0);
                M = T.multiply(S);
                PolyhedralBoundedSolidEulerConstructions.translationalSweepExtrudeFacePlanar(
                    solid,
                    solid.findFace(apexFace),
                    M,
                );
                prevRadius = nextRadius;
            }
            Cone.closeFaceToApex(solid, apexFace, apexIsBelow ? 0.0 : this.height);
        }
        return solid;
    }

    /**
    Open lamina of the lateral surface (see `exportToPolyhedralBoundedSolid`
    with `withCaps` false).
    */
    private buildOpenLamina(nsides: number): PolyhedralBoundedSolid {
        let solid: PolyhedralBoundedSolid;
        let k: number;

        if (this.topRadius <= VSDK.EPSILON || this.bottomRadius <= VSDK.EPSILON) {
            let apexIsBelow: boolean = this.bottomRadius <= VSDK.EPSILON;
            let diskZ: number = apexIsBelow ? this.height : 0.0;
            let apexZ: number = apexIsBelow ? 0.0 : this.height;
            //- Cone with apex: both faces of a disk as fans, center moved ----
            // The fans of faces 1 and 2 end at the vertices n+1 and n+2
            solid = Tube.createWasherLamina(0.0, apexIsBelow ? this.topRadius : this.bottomRadius, diskZ, nsides, true);
            solid.findVertex(nsides + 1)!.position = new Vector3Dd(0.0, 0.0, apexZ);
            solid.findVertex(nsides + 2)!.position = new Vector3Dd(0.0, 0.0, apexZ);
            PolyhedralBoundedSolidValidationEngine.validateIntermediate(solid, false);
            return solid;
        }

        //- Washer split in quadrilaterals, internal circle lifted ----------
        // The external circle has the vertices 1..n at z = 0; the internal
        // vertex at the angle of the external vertex k+1 is
        // n+1+((n-k) mod n). Each one is placed above its external pair,
        // scaled to the top radius, so both have exactly the same longitude
        // and the quadrilaterals between them are planar.
        solid = Tube.createWasherLamina(0.5 * this.bottomRadius, this.bottomRadius, 0.0, nsides, true);
        let scale: number = this.topRadius / this.bottomRadius;
        for (k = 0; k < nsides; k++) {
            let bottom: _PolyhedralBoundedSolidVertex | null = solid.findVertex(k + 1);
            let top: _PolyhedralBoundedSolidVertex | null = solid.findVertex(nsides + 1 + ((nsides - k) % nsides));
            top!.position = new Vector3Dd(bottom!.position.x() * scale, bottom!.position.y() * scale, this.height);
        }
        PolyhedralBoundedSolidValidationEngine.validateIntermediate(solid, false);
        return solid;
    }

    /**
    Open lamina of the side and one disk (both radii greater than 0): a cup
    whose rim is at the end without disk (see
    `exportToPolyhedralBoundedSolid`).
    */
    private buildCupLamina(nsides: number, bottomDisk: boolean): PolyhedralBoundedSolid {
        let rimRadius: number = bottomDisk ? this.topRadius : this.bottomRadius;
        let rimZ: number = bottomDisk ? this.height : 0.0;
        let diskRadius: number = bottomDisk ? this.bottomRadius : this.topRadius;
        let solid: PolyhedralBoundedSolid = PolyhedralBoundedSolidEulerConstructions.createCircularLamina(
            0.0,
            0.0,
            rimRadius,
            rimZ,
            nsides,
        );
        let T: Matrix4x4d = new Matrix4x4d();
        let S: Matrix4x4d = new Matrix4x4d();
        T = T.translation(0.0, 0.0, bottomDisk ? -this.height : this.height);
        S = S.scale(diskRadius / rimRadius, diskRadius / rimRadius, 1.0);
        let M: Matrix4x4d = T.multiply(S);

        // Face 1 of the rim lamina looks at +Z and face 2 at -Z. The face that
        // looks at the disk is swept first: its sweep is the outer sheet (side
        // and disk looking out); the sweep of the other face, against its
        // normal, is the inner sheet on the same places
        let outerFace: number = bottomDisk ? 2 : 1;
        PolyhedralBoundedSolidEulerConstructions.translationalSweepExtrudeFacePlanar(
            solid,
            solid.findFace(outerFace),
            M,
        );
        PolyhedralBoundedSolidEulerConstructions.translationalSweepExtrudeFacePlanar(
            solid,
            solid.findFace(3 - outerFace),
            M,
        );
        return solid;
    }

    /**
    Circular laminae of the disks, one shell each, in a new solid (empty
    without disks).
    */
    private buildDiskLaminae(nsides: number, bottomDisk: boolean, topDisk: boolean): PolyhedralBoundedSolid {
        if (!bottomDisk && !topDisk) {
            return new PolyhedralBoundedSolid();
        }
        let solid: PolyhedralBoundedSolid = PolyhedralBoundedSolidEulerConstructions.createCircularLamina(
            0.0,
            0.0,
            bottomDisk ? this.bottomRadius : this.topRadius,
            bottomDisk ? 0.0 : this.height,
            nsides,
        );
        if (bottomDisk && topDisk) {
            //- Second shell, built as the first one: vertices n+1..2n, faces 3, 4
            PolyhedralBoundedSolidEulerOperators.mvfs(
                solid,
                new Vector3Dd(this.topRadius, 0.0, this.height),
                nsides + 1,
                3,
            );
            PolyhedralBoundedSolidEulerConstructions.addArcToExistingFace(
                solid,
                3,
                nsides + 1,
                0.0,
                0.0,
                this.topRadius,
                this.height,
                0.0,
                ((nsides - 1) * 360.0) / nsides,
                nsides - 1,
            );
            PolyhedralBoundedSolidEulerOperators.smef(solid, 3, 2 * nsides, nsides + 1, 4);
            PolyhedralBoundedSolidValidationEngine.validateIntermediate(solid, false);
        }
        return solid;
    }
}
