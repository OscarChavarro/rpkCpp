import type { GeometryBounds } from "../element/GeometryBounds.js";
import { Double } from "../../../../../java/lang/Double.js";
import { PolyhedralBoundedSolidEulerConstructions } from "./polyhedralBoundedSolid/PolyhedralBoundedSolidEulerConstructions.js";
//= References:                                                             =
//= [MANT1988] Mantyla Martti. "An Introduction To Solid Modeling",         =
//=     Computer Science Press, 1988.                                       =

import { VSDK } from "../../../common/VSDK.js";
import { Vector3Dd } from "../../../common/linealAlgebra/Vector3Dd.js";
import { Matrix4x4d } from "../../../common/linealAlgebra/Matrix4x4d.js";
import type { Ray } from "../element/Ray.js";
import { RayHit } from "../element/RayHit.js";
import type { PolyhedralBoundedSolid } from "./polyhedralBoundedSolid/PolyhedralBoundedSolid.js";
import { PolyhedralBoundedSolidValidationEngine } from "./polyhedralBoundedSolid/PolyhedralBoundedSolidValidationEngine.js";
import { Tube } from "./Tube.js";
import { Solid } from "./Solid.js";

export class Cone extends Solid {
    private static readonly NO_HIT = Number.POSITIVE_INFINITY;

    private bottomRadius: number; // Radius at the base
    private topRadius: number; // Radius at the top
    private height: number; // Height

    private static readonly DEFAULT_CIRCUMFERENCE_DIVISIONS = 36;
    private static readonly DEFAULT_HEIGHT_DIVISIONS = 1;
    private static readonly MIN_CIRCUMFERENCE_DIVISIONS = 3;
    private static readonly MIN_HEIGHT_DIVISIONS = 1;

    public constructor(bottomRadius: number, topRadius: number, height: number) {
        super();
        this.bottomRadius = bottomRadius;
        this.topRadius = topRadius;
        this.height = height;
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

    /**
    Distance along the ray to the lateral surface, the points with
    x^2 + y^2 = radius(z)^2 and 0 <= z <= height, where the radius changes
    linearly from `bottomRadius` to `topRadius`. It includes the cylinder
    (constant radius), the cone (one radius is 0) and the truncated cone. A
    ray which starts inside the solid gets the point where it goes out.
    @return `NO_HIT` when there is no intersection
    */
    private lateralSurfaceDistance(ray: Ray): number {
        const ox = ray.getOrigin().x();
        const oy = ray.getOrigin().y();
        const oz = ray.getOrigin().z();
        const dx = ray.getDirection().x();
        const dy = ray.getDirection().y();
        const dz = ray.getDirection().z();
        const slope = (this.topRadius - this.bottomRadius) / this.height;
        const radiusAtOrigin = this.bottomRadius + slope * oz;
        const radiusChange = slope * dz;

        // A*t^2 + 2*B*t + C = 0
        const A = VSDK.square(dx) + VSDK.square(dy) - VSDK.square(radiusChange);
        const B = dx * ox + dy * oy - radiusChange * radiusAtOrigin;
        const C = VSDK.square(ox) + VSDK.square(oy) - VSDK.square(radiusAtOrigin);
        const discriminant = VSDK.square(B) - A * C;
        if (!(discriminant >= 0)) {
            return Cone.NO_HIT;
        }

        // This form has no cancellation, and the second root is still right
        // when A is 0 (a ray parallel to a line of the surface)
        const root = Math.sqrt(discriminant);
        const q = B > 0 ? -B - root : root - B;
        if (q === 0) {
            return Cone.NO_HIT;
        }
        const t0 = A !== 0 ? q / A : Cone.NO_HIT;
        const t1 = C / q;
        const nearT = Math.min(t0, t1);
        const farT = Math.max(t0, t1);
        if (this.isOnLateralSurface(oz, dz, nearT)) {
            return nearT;
        }
        return this.isOnLateralSurface(oz, dz, farT) ? farT : Cone.NO_HIT;
    }

    private isOnLateralSurface(oz: number, dz: number, t: number): boolean {
        if (!(t > VSDK.EPSILON) || t === Cone.NO_HIT) {
            return false;
        }
        const z = oz + dz * t;
        return z >= 0 && z <= this.height;
    }

    /**
    Distance along the ray to the disk of the given radius at height z.
    @return `NO_HIT` when there is no intersection
    */
    private static capDistance(ray: Ray, z: number, radius: number): number {
        const dz = ray.getDirection().z();
        if (dz === 0 || !(radius > 0)) {
            return Cone.NO_HIT;
        }
        const t = (z - ray.getOrigin().z()) / dz;
        if (!(t > VSDK.EPSILON)) {
            return Cone.NO_HIT;
        }
        const x = ray.getOrigin().x() + ray.getDirection().x() * t;
        const y = ray.getOrigin().y() + ray.getDirection().y() * t;
        return VSDK.square(x) + VSDK.square(y) <= VSDK.square(radius) ? t : Cone.NO_HIT;
    }

    /**
    Check the general interface contract in superclass method
    Geometry.doIntersectionFirstHit.

    Java overload `doIntersectionFirstHit(Ray inOutRay)`. The normal always
    points out of the solid, also in the hits of the rays which start inside
    it.
    @param inOutRay
    @return true if given ray intersects current Cone
    */
    public doIntersectionFirstHit(inOutRay: Ray): Ray | null;
    public override doIntersectionFirstHit(inOutRay: Ray, outHit: RayHit): boolean;
    public override doIntersectionFirstHit(inOutRay: Ray, outHit: RayHit | null): boolean;
    public override doIntersectionFirstHit(inOutRay: Ray, outHit?: RayHit | null): Ray | null | boolean {
        if (outHit === undefined) {
            const hit = new RayHit();
            if (this.doIntersectionFirstHit(inOutRay, hit)) {
                return hit.getRay();
            }
            return null;
        }

        if (!(this.height > 0) || !(this.bottomRadius >= 0) || !(this.topRadius >= 0)) {
            return false;
        }

        const lateralT = this.lateralSurfaceDistance(inOutRay);
        const bottomT = Cone.capDistance(inOutRay, 0, this.bottomRadius);
        const topT = Cone.capDistance(inOutRay, this.height, this.topRadius);
        const t = Math.min(lateralT, bottomT, topT);

        if (t === Cone.NO_HIT) {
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

        const x = inOutRay.getOrigin().x() + inOutRay.getDirection().x() * t;
        const y = inOutRay.getOrigin().y() + inOutRay.getDirection().y() * t;
        const z = inOutRay.getOrigin().z() + inOutRay.getDirection().z() * t;
        if (t === bottomT) {
            outHit.point = new Vector3Dd(x, y, 0);
            outHit.normal = new Vector3Dd(0, 0, -1);
        } else if (t === topT) {
            outHit.point = new Vector3Dd(x, y, this.height);
            outHit.normal = new Vector3Dd(0, 0, 1);
        } else {
            const slope = (this.topRadius - this.bottomRadius) / this.height;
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
    public override doExtraInformation(inRay: Ray, _inT: number, outData: RayHit): void {
        const hit = new RayHit();
        if (this.doIntersectionFirstHit(inRay.withT(Number.MAX_VALUE), hit)) {
            outData.clone(hit);
        }
    }

    /**
    Check the general interface contract in superclass method
    Geometry.doContainmentTest. The cone (or truncated cone, or cylinder)
    has its axis along Z, its base of radius `bottomRadius` at z = 0 and its
    top of radius `topRadius` at z = `height`. The distance to the side is
    measured perpendicular to the side, so the tolerance is the same for the
    side and for the caps.
    @param p point to classify, in the space of the cone
    @param distanceTolerance distance to the surface of the cone under which
    the point is classified as `LIMIT`
    @return INSIDE, OUTSIDE or LIMIT constant value
    */
    public override doContainmentTest(p: Vector3Dd, distanceTolerance: number): number {
        if (this.height <= 0) {
            return Cone.OUTSIDE;
        }
        const z = p.z();
        const radialDistance = Math.sqrt(p.x() * p.x() + p.y() * p.y());
        const radiusAtZ = this.bottomRadius + (this.topRadius - this.bottomRadius) * (z / this.height);
        const radiusChange = this.bottomRadius - this.topRadius;
        const sideCosine = this.height / Math.sqrt(this.height * this.height + radiusChange * radiusChange);
        const sideDistance = (radialDistance - radiusAtZ) * sideCosine;

        if (z < -distanceTolerance || z > this.height + distanceTolerance || sideDistance > distanceTolerance) {
            return Cone.OUTSIDE;
        }
        if (z > distanceTolerance && z < this.height - distanceTolerance && sideDistance < -distanceTolerance) {
            return Cone.INSIDE;
        }
        return Cone.LIMIT;
    }

    // Finite solid bounds: |x|,|y| <= max radius and 0 <= z <= height.
    public override getBounds(result: GeometryBounds): void {
        const r = this.bottomRadius > this.topRadius ? this.bottomRadius : this.topRadius;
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

    /**
    @return a new 6 valued double array containing the coordinates of a min-max
    bounding box for current geometry.
    */
    public override getMinMax(): Float64Array {
        // TODO!
        const minmax = new Float64Array(6);

        const r = Math.max(this.bottomRadius, this.topRadius);

        minmax[0] = -r;
        minmax[1] = -r;
        minmax[2] = 0;
        minmax[3] = r;
        minmax[4] = r;
        minmax[5] = this.height;

        return minmax;
    }

    /**
    Java overloads `exportToPolyhedralBoundedSolid()` and
    `exportToPolyhedralBoundedSolid(int circumferenceDivisions, int heightDivisions)`,
    with the C++ `withCaps` parameter (default true).

    Boundary representation of the cone (a cylinder when both radii are
    equal), with its base on the plane z = 0 and its axis on +Z. The rings
    of vertices start at +X and go counterclockwise seen from +Z.

    With `withCaps` true (default) it is the closed solid: the lateral
    surface plus     the disks of the radii which are not zero.

    With `withCaps` false it is a valid boundary representation of the
    lateral surface alone, an open curved surface without caps: a lamina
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
    @param withCaps true for the closed solid, false for the open lamina of
    the lateral surface
    @return a new boundary representation of the cone
    */
    public override exportToPolyhedralBoundedSolid(): PolyhedralBoundedSolid;
    public override exportToPolyhedralBoundedSolid(
        circumferenceDivisions: number,
        heightDivisions: number,
        withCaps?: boolean,
    ): PolyhedralBoundedSolid;
    public override exportToPolyhedralBoundedSolid(
        circumferenceDivisions?: number,
        heightDivisions?: number,
        withCaps = true,
    ): PolyhedralBoundedSolid {
        if (circumferenceDivisions === undefined || heightDivisions === undefined) {
            return this.buildPolyhedralBoundedSolid(
                Cone.DEFAULT_CIRCUMFERENCE_DIVISIONS,
                Cone.DEFAULT_HEIGHT_DIVISIONS,
            );
        }
        const normalizedCircumferenceDivisions = Math.max(Cone.MIN_CIRCUMFERENCE_DIVISIONS, circumferenceDivisions);
        const normalizedHeightDivisions = Math.max(Cone.MIN_HEIGHT_DIVISIONS, heightDivisions);

        if (!withCaps) {
            return this.buildOpenLamina(normalizedCircumferenceDivisions);
        }
        if (
            normalizedCircumferenceDivisions === Cone.DEFAULT_CIRCUMFERENCE_DIVISIONS &&
            normalizedHeightDivisions === Cone.DEFAULT_HEIGHT_DIVISIONS
        ) {
            return this.exportToPolyhedralBoundedSolid();
        }

        return this.buildPolyhedralBoundedSolid(normalizedCircumferenceDivisions, normalizedHeightDivisions);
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
        const apexIsBelow = this.bottomRadius <= VSDK.EPSILON;
        const apexIsAbove = this.topRadius <= VSDK.EPSILON;
        const hasApex = apexIsBelow !== apexIsAbove;
        // The only disk of a cone with its apex below is the one at the top
        const diskRadius = hasApex && apexIsBelow ? this.topRadius : this.bottomRadius;
        const diskZ = hasApex && apexIsBelow ? this.height : 0.0;
        let T: Matrix4x4d;
        let S: Matrix4x4d;
        let M: Matrix4x4d;

        const solid = PolyhedralBoundedSolidEulerConstructions.createCircularLamina(
            0.0,
            0.0,
            diskRadius,
            diskZ,
            nsides,
        );

        if (this.topRadius > VSDK.EPSILON && this.bottomRadius > VSDK.EPSILON) {
            let prevRadius = this.bottomRadius;
            const zStep = this.height / heightDivisions;
            let i: number;
            for (i = 1; i <= heightDivisions; i++) {
                const nextRadius = this.bottomRadius + (this.topRadius - this.bottomRadius) * (i / heightDivisions);
                const f = nextRadius / prevRadius;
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
            const apexFace = apexIsBelow ? 2 : 1;
            let prevRadius = diskRadius;
            const zStep = (apexIsBelow ? -this.height : this.height) / heightDivisions;
            let i: number;
            for (i = 1; i < heightDivisions; i++) {
                const nextRadius = diskRadius * (1.0 - i / heightDivisions);
                const f = nextRadius / prevRadius;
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
            const apexIsBelow = this.bottomRadius <= VSDK.EPSILON;
            const diskZ = apexIsBelow ? this.height : 0.0;
            const apexZ = apexIsBelow ? 0.0 : this.height;
            //- Cone with apex: both faces of a disk as fans, center moved ----
            // The fans of faces 1 and 2 end at the vertices n+1 and n+2
            solid = Tube.createWasherLamina(0.0, apexIsBelow ? this.topRadius : this.bottomRadius, diskZ, nsides, true);
            solid.findVertex(nsides + 1)!.position = new Vector3Dd(0.0, 0.0, apexZ);
            solid.findVertex(nsides + 2)!.position = new Vector3Dd(0.0, 0.0, apexZ);
            PolyhedralBoundedSolidValidationEngine.validateIntermediate(solid);
            return solid;
        }

        //- Washer split in quadrilaterals, internal circle lifted ----------
        // The external circle has the vertices 1..n at z = 0; the internal
        // vertex at the angle of the external vertex k+1 is
        // n+1+((n-k) mod n). Each one is placed above its external pair,
        // scaled to the top radius, so both have exactly the same longitude
        // and the quadrilaterals between them are planar.
        solid = Tube.createWasherLamina(0.5 * this.bottomRadius, this.bottomRadius, 0.0, nsides, true);
        const scale = this.topRadius / this.bottomRadius;
        for (k = 0; k < nsides; k++) {
            const bottom = solid.findVertex(k + 1)!;
            const top = solid.findVertex(nsides + 1 + ((nsides - k) % nsides))!;
            top.position = new Vector3Dd(bottom.position.x() * scale, bottom.position.y() * scale, this.height);
        }
        PolyhedralBoundedSolidValidationEngine.validateIntermediate(solid);
        return solid;
    }
}
