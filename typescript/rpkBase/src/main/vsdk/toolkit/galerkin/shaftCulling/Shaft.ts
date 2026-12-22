import { Numeric } from "../../environment/geometry/elements/Numeric";
import { Ray } from "@vitral/base/vsdk/toolkit/environment/geometry/element/Ray";
import { Vector3Dd } from "@vitral/base/vsdk/toolkit/common/linealAlgebra/Vector3Dd";
import { RayHitFlag } from "../../environment/geometry/elements/RayHitFlag";
import { ConvexPolygon } from "../../scene/ConvexPolygon";
import { AxisAlignedBoundingBox } from "@vitral/base/vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/AxisAlignedBoundingBox";
import { Compound } from "../../skin/Compound";
import { RpkGeometry } from "../../skin/RpkGeometry";
import { GeometryClassId } from "../../skin/GeometryClassId";
import { Patch } from "../../environment/geometry/elements/Patch";
import { PatchSet } from "../../skin/PatchSet";
import { RayExclusionSet } from "../../environment/geometry/elements/RayExclusionSet";
import { RpkRayHit } from "../../environment/geometry/elements/RpkRayHit";
import type { FaceBoundsTable } from "../../scene/FaceBoundsTable";
import { ShaftCullStrategy } from "./ShaftCullStrategy";
import { ShaftPlane } from "./ShaftPlane";
import { ShaftPlanePosition } from "./ShaftPlanePosition";
import { VSDK } from "@vitral/base/vsdk/toolkit/common/VSDK";

export class Shaft {
  private static readonly NO_EXCLUSIONS = new RayExclusionSet();

  private static lowerBoundContribution(own: number, other: number, epsilon: number, ownFlag: boolean[], otherFlag: boolean[], index: number): void {
    if (own < other) {
      ownFlag[index] = true;
    }
    else {
      const difference = own - other;
      if (!(difference > -epsilon && difference < epsilon)) {
        otherFlag[index] = true;
      }
    }
  }

  private static upperBoundContribution(own: number, other: number, epsilon: number, ownFlag: boolean[], otherFlag: boolean[], index: number): void {
    if (own > other) {
      ownFlag[index] = true;
    }
    else {
      const difference = own - other;
      if (!(difference > -epsilon && difference < epsilon)) {
        otherFlag[index] = true;
      }
    }
  }

  /**
  Returns one of the six bounds of a box: bounds 0, 1 and 2 are the x, y and z
  components of its minimum corner, bounds 3, 4 and 5 those of its maximum corner
  */
  private static boundValue(box: AxisAlignedBoundingBox, bound: number): number {
    return bound < Shaft.NUMBER_OF_AXES ? box.getMin().component(bound) : box.getMax().component(bound - Shaft.NUMBER_OF_AXES);
  }

  /**
  Evaluates n . c + d for the corner c of the box nearest to the negative side of
  the plane: on each axis, the minimum bound where the normal is positive and the
  maximum bound elsewhere
  */
  private static nearestCornerValue(plane: ShaftPlane, box: AxisAlignedBoundingBox): number {
    const min = box.getMin();
    const max = box.getMax();
    return plane.n[0]! * (plane.n[0]! > 0.0 ? min.x() : max.x()) +
      plane.n[1]! * (plane.n[1]! > 0.0 ? min.y() : max.y()) +
      plane.n[2]! * (plane.n[2]! > 0.0 ? min.z() : max.z()) +
      plane.d;
  }

  /**
  Evaluates n . c + d for the corner c of the box farthest from the negative side
  of the plane, the one opposite to the nearest corner
  */
  private static farthestCornerValue(plane: ShaftPlane, box: AxisAlignedBoundingBox): number {
    const min = box.getMin();
    const max = box.getMax();
    return plane.n[0]! * (plane.n[0]! > 0.0 ? max.x() : min.x()) +
      plane.n[1]! * (plane.n[1]! > 0.0 ? max.y() : min.y()) +
      plane.n[2]! * (plane.n[2]! > 0.0 ? max.z() : min.z()) +
      plane.d;
  }

  /**
  For each of the six bounds of the boxes (indexed as in boundValue), flags in
  hasMinMax1 when box1 extends further than box2, and in hasMinMax2 when box2
  extends further by more than epsilon. These flags mark the culled edges of the
  extent box [HAIN1991]. C++ passes each flag by pointer; here the flag arrays
  and the index
  */
  private static computeContributionFlags(
    box1: AxisAlignedBoundingBox,
    box2: AxisAlignedBoundingBox,
    hasMinMax1: boolean[],
    hasMinMax2: boolean[],
    epsilon: number,
  ): void {
    const min1 = box1.getMin();
    const min2 = box2.getMin();
    const max1 = box1.getMax();
    const max2 = box2.getMax();
    for (let axis = 0; axis < Shaft.NUMBER_OF_AXES; axis++) {
      const upper = axis + Shaft.NUMBER_OF_AXES;
      Shaft.lowerBoundContribution(min1.component(axis), min2.component(axis), epsilon, hasMinMax1, hasMinMax2, axis);
      Shaft.upperBoundContribution(max1.component(axis), max2.component(axis), epsilon, hasMinMax1, hasMinMax2, upper);
    }
  }

  private createPatchSetWithPool(patches: Patch[] | null, epsilon: number): PatchSet {
    // The union of the face bounds, from the scene's table: the same box
    // RpkGeometry.patchListBounds computes from the vertices
    let patchBounds = AxisAlignedBoundingBox.empty();
    for (let i = 0; patches !== null && i < patches.length; i++) {
      patchBounds = patchBounds.enclosing(this.faceBounds.get(patches[i]!.getFaceIndex()));
    }
    const p = new PatchSet(patches, patchBounds, epsilon);
    p.setMemoryPoolManaged(true);
    return p;
  }

  private readonly faceBounds: FaceBoundsTable; // Owned by the scene; bounds of the culled patches

  private static readonly MAX_SKIP_ELEMENTS = 2;
  private static readonly SHAFT_MAX_PLANES = 16;
  private static readonly NUMBER_OF_AXES = 3;
  private static readonly MIN_MAX_DIMENSIONS = 2 * Shaft.NUMBER_OF_AXES; // Bounds of a box: minimum then maximum corner
  private static readonly NONE = -1;

  private referenceItem1: AxisAlignedBoundingBox | null;
  private referenceItem2: AxisAlignedBoundingBox | null;
  private extentBoundingBox: AxisAlignedBoundingBox;
  private readonly planeSet: ShaftPlane[];
  private numberOfPlanesInSet: number;

  private readonly patchIdsToOmit: number[];
  private numberOfGeometriesToOmit: number;
  private readonly geometryIdsToAvoidOpening: number[];
  private numberOfGeometriesToAvoidOpen: number;

  private center1: Vector3Dd;
  private center2: Vector3Dd;
  private cut: boolean;

  public constructor(inFaceBounds: FaceBoundsTable) {
    this.faceBounds = inFaceBounds;
    this.referenceItem1 = null;
    this.referenceItem2 = null;
    this.extentBoundingBox = AxisAlignedBoundingBox.empty();
    this.planeSet = new Array<ShaftPlane>(Shaft.SHAFT_MAX_PLANES);
    for (let i = 0; i < this.planeSet.length; i++) {
      this.planeSet[i] = new ShaftPlane();
    }
    this.numberOfPlanesInSet = 0;
    this.patchIdsToOmit = new Array<number>(Shaft.MAX_SKIP_ELEMENTS).fill(0);
    this.geometryIdsToAvoidOpening = new Array<number>(Shaft.MAX_SKIP_ELEMENTS).fill(0);
    this.numberOfGeometriesToOmit = 0;
    this.numberOfGeometriesToAvoidOpen = 0;
    this.center1 = new Vector3Dd();
    this.center2 = new Vector3Dd();
    this.cut = false;
  }

  private static fma(a: number, b: number, c: number): number {
    return a * b + c;
  }

  public static freeCandidateList(candidateList: RpkGeometry[] | null): void {
    if (candidateList === null) {
      return;
    }

    for (let i = candidateList.length - 1; i >= 0; i--) {
      const geometry = candidateList[i];
      if (geometry !== null && geometry !== undefined && geometry.shaftCullGeometry) {
        RpkGeometry.destroy(geometry);
      }
    }
    candidateList.length = 0;
  }

  public isCut(): boolean {
    return this.cut;
  }

  public setShaftOmit(patch: Patch | null): void {
    if (patch === null || this.numberOfGeometriesToOmit >= Shaft.MAX_SKIP_ELEMENTS) {
      return;
    }
    this.patchIdsToOmit[this.numberOfGeometriesToOmit++] = patch.id;
  }

  public setShaftDontOpen(geometry: RpkGeometry | null): void {
    if (geometry === null || this.numberOfGeometriesToAvoidOpen >= Shaft.MAX_SKIP_ELEMENTS) {
      return;
    }
    this.geometryIdsToAvoidOpening[this.numberOfGeometriesToAvoidOpen++] = geometry.id;
  }

  public constructFromBoundingBoxes(boundingBox1: AxisAlignedBoundingBox | null, boundingBox2: AxisAlignedBoundingBox | null, epsilon: number): void {
    this.numberOfGeometriesToOmit = 0;
    this.numberOfGeometriesToAvoidOpen = 0;
    this.cut = false;

    this.referenceItem1 = boundingBox1;
    this.referenceItem2 = boundingBox2;
    if (this.referenceItem1 === null || this.referenceItem2 === null) {
      this.numberOfPlanesInSet = 0;
      return;
    }

    this.center1 = this.referenceItem1.centroid();
    this.center2 = this.referenceItem2.centroid();

    const hasMinMax1 = new Array<boolean>(Shaft.MIN_MAX_DIMENSIONS).fill(false);
    const hasMinMax2 = new Array<boolean>(Shaft.MIN_MAX_DIMENSIONS).fill(false);

    this.extentBoundingBox = this.referenceItem1.enclosing(this.referenceItem2);
    Shaft.computeContributionFlags(this.referenceItem1, this.referenceItem2, hasMinMax1, hasMinMax2, epsilon);

    let localPlaneIndex = 0;
    for (let i = 0; i < Shaft.MIN_MAX_DIMENSIONS; i++) {
      if (!hasMinMax1[i]) {
        continue;
      }

      for (let j = 0; j < Shaft.MIN_MAX_DIMENSIONS; j++) {
        const a = i % Shaft.NUMBER_OF_AXES; // Directions
        const b = j % Shaft.NUMBER_OF_AXES;

        if (!hasMinMax2[j] || a === b) {
          continue;
        }

        const u1 = Shaft.boundValue(this.referenceItem1, i);
        const v1 = Shaft.boundValue(this.referenceItem1, j);
        const u2 = Shaft.boundValue(this.referenceItem2, i);
        const v2 = Shaft.boundValue(this.referenceItem2, j);

        let du: number;
        let dv: number;

        if ((i < Shaft.NUMBER_OF_AXES) === (j < Shaft.NUMBER_OF_AXES)) {
          // Both bounds on the minimum corner, or both on the maximum one
          du = v2 - v1;
          dv = u1 - u2;
        }
        else {
          du = v1 - v2;
          dv = u2 - u1;
        }

      const localPlane = this.planeSet[localPlaneIndex]!;
        localPlane.n[a] = du;
        localPlane.n[b] = dv;
        localPlane.n[3 - a - b] = 0.0;
        const dExpr = -(du * u1 + dv * v1);
        let dResolved = dExpr;
        if (Math.abs(dResolved) <= 1.0e-10) {
          const dFma = -Shaft.fma(dv, v1, du * u1);
          if (dFma !== 0.0 && Math.abs(dFma) <= 1.0e-5) {
            dResolved = dFma;
          }
        }
        localPlane.d = dResolved;

        localPlaneIndex++;
      }
    }
    this.numberOfPlanesInSet = localPlaneIndex;
  }

  private static testPolygonWithRespectToPlane(polygon: ConvexPolygon, normal: Vector3Dd, d: number, epsilon: number): ShaftPlanePosition {
    let out = false;
    let inside = false;

    for (let i = 0; i < polygon.numberOfVertices; i++) {
      const vtx = polygon.vertex[i];
      if (vtx === undefined) {
        continue;
      }
      const e = normal.dotProduct(vtx) + d;
      const tolerance = Math.abs(d) * epsilon + (epsilon * vtx.manhattanLength());
      out = out || (e > tolerance);
      inside = inside || (e < -tolerance);
      if (out && inside) {
        return ShaftPlanePosition.OVERLAP;
      }
    }

    if (out) {
      return ShaftPlanePosition.OUTSIDE;
    }
    return inside ? ShaftPlanePosition.INSIDE : ShaftPlanePosition.COPLANAR;
  }

  private static verifyPolygonWithRespectToPlane(
    polygon: ConvexPolygon,
    normal: Vector3Dd,
    d: number,
    side: ShaftPlanePosition,
    epsilon: number,
  ): boolean {
    let out = false;
    let inside = false;

    for (let i = 0; i < polygon.numberOfVertices; i++) {
      const vtx = polygon.vertex[i];
      if (vtx === undefined) {
        continue;
      }
      const e = normal.dotProduct(vtx) + d;
      const tolerance = Math.abs(d) * epsilon + (epsilon * vtx.manhattanLength());
      out = out || e > tolerance;
      if (out && side === ShaftPlanePosition.INSIDE) {
        return false;
      }
      inside = inside || e < -tolerance;
      if (inside && side === ShaftPlanePosition.OUTSIDE) {
        return false;
      }
    }

    if (inside) {
      if (side === ShaftPlanePosition.INSIDE) {
        return true;
      }
    }
    else if (out) {
      if (side === ShaftPlanePosition.OUTSIDE) {
        return true;
      }
    }
    return false;
  }

  private static testPointWithRespectToPlane(p: Vector3Dd, normal: Vector3Dd, d: number, epsilon: number): ShaftPlanePosition {
    const tolerance = Math.abs(d * epsilon) + (epsilon * p.manhattanLength());
    const e = normal.dotProduct(p) + d;
    if (e < -tolerance) {
      return ShaftPlanePosition.INSIDE;
    }
    if (e > +tolerance) {
      return ShaftPlanePosition.OUTSIDE;
    }
    return ShaftPlanePosition.COPLANAR;
  }

  private static compareShaftPlanes(plane1: ShaftPlane, plane2: ShaftPlane, epsilon: number): number {
    if ((plane1.n[0] ?? 0.0) < (plane2.n[0] ?? 0.0) - epsilon) {
      return -1;
    }
    else if ((plane1.n[0] ?? 0.0) > (plane2.n[0] ?? 0.0) + epsilon) {
      return +1;
    }

    if ((plane1.n[1] ?? 0.0) < (plane2.n[1] ?? 0.0) - epsilon) {
      return -1;
    }
    else if ((plane1.n[1] ?? 0.0) > (plane2.n[1] ?? 0.0) + epsilon) {
      return +1;
    }

    if ((plane1.n[2] ?? 0.0) < (plane2.n[2] ?? 0.0) - epsilon) {
      return -1;
    }
    else if ((plane1.n[2] ?? 0.0) > (plane2.n[2] ?? 0.0) + epsilon) {
      return +1;
    }

    const tolerance = Math.abs(Math.max(plane1.d, plane2.d) * epsilon);
    if (plane1.d < plane2.d - tolerance) {
      return -1;
    }
    else if (plane1.d > plane2.d + tolerance) {
      return +1;
    }
    return 0;
  }

  private uniqueShaftPlane(parameterPlane: ShaftPlane, epsilon: number): boolean {
    for (let i = 0; this.planeSet[i] !== parameterPlane; i++) {
      if (Shaft.compareShaftPlanes(this.planeSet[i]!, parameterPlane, epsilon) === 0) {
        return false;
      }
    }
    return true;
  }

  private static fillInPlane(plane: ShaftPlane, nx: number, ny: number, nz: number, d: number): void {
    plane.n[0] = nx;
    plane.n[1] = ny;
    plane.n[2] = nz;
    plane.d = d;
  }

  private constructPolygonToPolygonPlanes(polygon1: ConvexPolygon, polygon2: ConvexPolygon, epsilon: number): void {
    let normal = new Vector3Dd();
    let localPlaneIndex = this.numberOfPlanesInSet;
    let maxPlanesPerEdge: number;

    normal = polygon1.normal;
    switch (Shaft.testPolygonWithRespectToPlane(polygon2, normal, polygon1.planeConstant, epsilon)) {
      case ShaftPlanePosition.INSIDE:
        Shaft.fillInPlane(this.planeSet[localPlaneIndex]!, polygon1.normal.x(), polygon1.normal.y(), polygon1.normal.z(), polygon1.planeConstant);
        if (this.uniqueShaftPlane(this.planeSet[localPlaneIndex]!, epsilon)) {
          localPlaneIndex++;
        }
        maxPlanesPerEdge = 1;
        break;
      case ShaftPlanePosition.OUTSIDE:
        Shaft.fillInPlane(this.planeSet[localPlaneIndex]!, -polygon1.normal.x(), -polygon1.normal.y(), -polygon1.normal.z(), -polygon1.planeConstant);
        if (this.uniqueShaftPlane(this.planeSet[localPlaneIndex]!, epsilon)) {
          localPlaneIndex++;
        }
        maxPlanesPerEdge = 1;
        break;
      case ShaftPlanePosition.OVERLAP:
        maxPlanesPerEdge = 2;
        break;
      default:
        return;
    }

    for (let i = 0; i < polygon1.numberOfVertices; i++) {
      const current = polygon1.vertex[i];
      const next = polygon1.vertex[(i + 1) % polygon1.numberOfVertices];
      if (current === undefined || next === undefined) {
        continue;
      }
      let planesFoundForEdge = 0;

      for (let j = 0; j < polygon2.numberOfVertices && planesFoundForEdge < maxPlanesPerEdge; j++) {
        const other = polygon2.vertex[j];
        if (other === undefined) {
          continue;
        }

        normal = other.subtract(next).crossProduct(current.subtract(next));
        const localNorm = normal.length();
        if (localNorm < epsilon) {
          continue;
        }
        normal = normal.multiplyByInverse(localNorm, epsilon);
        const dNaive = -normal.dotProduct(current);
        const dExtended = -((normal.x() * current.x()) + (normal.y() * current.y()) + (normal.z() * current.z()));
        const dFma = -Shaft.fma(normal.z(), current.z(), normal.x() * current.x() + normal.y() * current.y());
        let d = dNaive;
        if (Math.abs(d) <= 1.0e-10) {
          if (dFma !== 0.0 && Math.abs(dFma) <= 1.0e-5) {
            d = dFma;
          }
          else if (dExtended !== 0.0 && Math.abs(dExtended) <= 1.0e-5) {
            d = Math.abs(dExtended);
          }
        }

        let side = Shaft.testPointWithRespectToPlane(
          polygon1.vertex[(i + 2) % polygon1.numberOfVertices] ?? current,
          normal,
          d, epsilon
        );
        for (let k = (i + 3) % polygon1.numberOfVertices; k !== i; k = (k + 1) % polygon1.numberOfVertices) {
          const nSide = Shaft.testPointWithRespectToPlane(polygon1.vertex[k] ?? current, normal, d, epsilon);
          if (side === ShaftPlanePosition.COPLANAR) {
            side = nSide;
          }
          else if (nSide !== ShaftPlanePosition.COPLANAR && side !== nSide) {
            side = ShaftPlanePosition.OVERLAP;
          }
        }
        if (side !== ShaftPlanePosition.INSIDE && side !== ShaftPlanePosition.OUTSIDE) {
          continue;
        }

        if (Shaft.verifyPolygonWithRespectToPlane(polygon2, normal, d, side, epsilon)) {
          if (side === ShaftPlanePosition.INSIDE) {
            Shaft.fillInPlane(this.planeSet[localPlaneIndex]!, normal.x(), normal.y(), normal.z(), d);
          }
          else {
            Shaft.fillInPlane(this.planeSet[localPlaneIndex]!, -normal.x(), -normal.y(), -normal.z(), -d);
          }
          if (this.uniqueShaftPlane(this.planeSet[localPlaneIndex]!, epsilon)) {
            localPlaneIndex++;
          }
          planesFoundForEdge++;
        }
      }
    }

    this.numberOfPlanesInSet = localPlaneIndex;
  }

  public constructFromPolygonToPolygon(polygon1: ConvexPolygon, polygon2: ConvexPolygon, epsilon: number): void {
    this.referenceItem1 = null;
    this.referenceItem2 = null;

    this.extentBoundingBox = polygon1.bounds;
    this.extentBoundingBox = this.extentBoundingBox.enclosing(polygon2.bounds);

    this.patchIdsToOmit[0] = Shaft.NONE;
    this.patchIdsToOmit[1] = Shaft.NONE;
    this.geometryIdsToAvoidOpening[0] = Shaft.NONE;
    this.geometryIdsToAvoidOpening[1] = Shaft.NONE;
    this.numberOfGeometriesToOmit = 0;
    this.numberOfGeometriesToAvoidOpen = 0;
    this.cut = false;

    const poly1v0 = polygon1.vertex[0];
    if (poly1v0 === undefined) {
      return;
    }
    this.center1 = poly1v0;
    for (let i = 1; i < polygon1.numberOfVertices; i++) {
      const v = polygon1.vertex[i];
      if (v !== undefined) {
        this.center1 = this.center1.add(v);
      }
    }
    this.center1 = this.center1.multiplyByInverse(polygon1.numberOfVertices, epsilon);

    const poly2v0 = polygon2.vertex[0];
    if (poly2v0 === undefined) {
      return;
    }
    this.center2 = poly2v0;
    for (let i = 1; i < polygon2.numberOfVertices; i++) {
      const v = polygon2.vertex[i];
      if (v !== undefined) {
        this.center2 = this.center2.add(v);
      }
    }
    this.center2 = this.center2.multiplyByInverse(polygon2.numberOfVertices, epsilon);

    this.numberOfPlanesInSet = 0;
    this.constructPolygonToPolygonPlanes(polygon1, polygon2, epsilon);
    this.constructPolygonToPolygonPlanes(polygon2, polygon1, epsilon);
  }

  private static evaluatePlane(plane: ShaftPlane, x: number, y: number, z: number): number {
    return Shaft.fma(plane.n[1] ?? 0.0, y, Shaft.fma(plane.n[0] ?? 0.0, x, Shaft.fma(plane.n[2] ?? 0.0, z, plane.d)));
  }

  private boundingBoxTest(parameterBoundingBox: AxisAlignedBoundingBox, epsilon: number): ShaftPlanePosition {
    // Test against extent box
    if (parameterBoundingBox.isDisjointFrom(this.extentBoundingBox)) {
      return ShaftPlanePosition.OUTSIDE;
    }

    // Test against plane set: if nearest corner of the bounding box is on or
    // outside any shaft plane, the object is outside the shaft
    for (let i = 0; i < this.numberOfPlanesInSet; i++) {
      const localPlane = this.planeSet[i]!;
      if (Shaft.nearestCornerValue(localPlane, parameterBoundingBox) > -Math.abs(localPlane.d * epsilon)) {
        return ShaftPlanePosition.OUTSIDE;
      }
    }

    // Test against reference volumeListsOfItems
    if (
      (this.referenceItem1 !== null && !parameterBoundingBox.isDisjointFrom(this.referenceItem1))
      || (this.referenceItem2 !== null && !parameterBoundingBox.isDisjointFrom(this.referenceItem2))
    ) {
      return ShaftPlanePosition.OVERLAP;
    }

    // If the bounding box survives all previous tests, it must overlap or be inside the
    // shaft. If the farthest corner of the bounding box is outside any shaft-plane, it
    // overlaps the shaft, otherwise it is inside the shaft
    for (let i = 0; i < this.numberOfPlanesInSet; i++) {
      const localPlane = this.planeSet[i]!;
      if (Shaft.farthestCornerValue(localPlane, parameterBoundingBox) > Math.abs(localPlane.d * epsilon)) {
        return ShaftPlanePosition.OVERLAP;
      }
    }

    return ShaftPlanePosition.INSIDE;
  }

  // Scratch storage reused across shaftPatchTest calls (single threaded
  // rendering core, no recursion; the C++ port keeps these on the stack).
  // Every slot that is read is written first on each call.
  private static readonly shaftPatchTestScratchInAll = new Array<number>(Patch.MAXIMUM_VERTICES_PER_PATCH).fill(0);
  private static readonly shaftPatchTestScratchTMin = new Array<number>(Patch.MAXIMUM_VERTICES_PER_PATCH).fill(0.0);
  private static readonly shaftPatchTestScratchTMax = new Array<number>(Patch.MAXIMUM_VERTICES_PER_PATCH).fill(0.0);
  private static readonly shaftPatchTestScratchPTol = new Array<number>(Patch.MAXIMUM_VERTICES_PER_PATCH).fill(0.0);
  private static readonly shaftPatchTestScratchE = new Array<number>(Patch.MAXIMUM_VERTICES_PER_PATCH).fill(0.0);
  private static readonly shaftPatchTestScratchSide =
    new Array<ShaftPlanePosition>(Patch.MAXIMUM_VERTICES_PER_PATCH).fill(ShaftPlanePosition.COPLANAR);
  private static readonly shaftPatchTestScratchHitStore = new RpkRayHit();
  private static readonly shaftPatchTestScratchDistance = [0.0];

  private shaftPatchTest(patch: Patch, epsilon: number): ShaftPlanePosition {
    const inAll = Shaft.shaftPatchTestScratchInAll;
    const tMin = Shaft.shaftPatchTestScratchTMin;
    const tMax = Shaft.shaftPatchTestScratchTMax;
    const pTol = Shaft.shaftPatchTestScratchPTol;
    const hitStore = Shaft.shaftPatchTestScratchHitStore;

    let someOut = false;
    for (let j = 0; j < patch.numberOfVertices; j++) {
      inAll[j] = 1;
      tMin[j] = 0.0;
      tMax[j] = 1.0;
      pTol[j] = epsilon * patch.vertex[j]!.point.manhattanLength();
    }

    for (let i = 0; i < this.numberOfPlanesInSet; i++) {
      const localPlane = this.planeSet[i]!;
      const e = Shaft.shaftPatchTestScratchE;
      const side = Shaft.shaftPatchTestScratchSide;
      let inside = false;
      let out = false;

      for (let j = 0; j < patch.numberOfVertices; j++) {
        const v = patch.vertex[j]!.point;
        e[j] = Shaft.evaluatePlane(localPlane, v.x(), v.y(), v.z());
        const tolerance = Math.abs(localPlane.d) * epsilon + (pTol[j] ?? 0.0);
        side[j] = ShaftPlanePosition.COPLANAR;
        if ((e[j] ?? 0.0) > tolerance) {
          side[j] = ShaftPlanePosition.OUTSIDE;
          out = true;
        }
        else if ((e[j] ?? 0.0) < -tolerance) {
          side[j] = ShaftPlanePosition.INSIDE;
          inside = true;
        }
        if (side[j] !== ShaftPlanePosition.INSIDE) {
          inAll[j] = 0;
        }
      }

      if (!inside) {
        return ShaftPlanePosition.OUTSIDE;
      }

      if (out) {
        someOut = true;

        for (let j = 0; j < patch.numberOfVertices; j++) {
          const k = (j + 1) % patch.numberOfVertices;
          if ((side[j] ?? ShaftPlanePosition.COPLANAR) !== (side[k] ?? ShaftPlanePosition.COPLANAR)) {
            if ((side[k] ?? ShaftPlanePosition.COPLANAR) === ShaftPlanePosition.OUTSIDE) {
              if ((side[j] ?? ShaftPlanePosition.COPLANAR) === ShaftPlanePosition.INSIDE) {
                if ((tMax[j] ?? 0.0) > (tMin[j] ?? 0.0)) {
                  const t = (e[j] ?? 0.0) / ((e[j] ?? 0.0) - (e[k] ?? 0.0));
                  if (t < (tMax[j] ?? 0.0)) {
                    tMax[j] = t;
                  }
                }
              }
              else {
                tMax[j] = -epsilon;
              }
            }
            else if ((side[j] ?? ShaftPlanePosition.COPLANAR) === ShaftPlanePosition.OUTSIDE) {
              if ((side[k] ?? ShaftPlanePosition.COPLANAR) === ShaftPlanePosition.INSIDE) {
                if ((tMin[j] ?? 0.0) < (tMax[j] ?? 0.0)) {
                  const t = (e[j] ?? 0.0) / ((e[j] ?? 0.0) - (e[k] ?? 0.0));
                  if (t > (tMin[j] ?? 0.0)) {
                    tMin[j] = t;
                  }
                }
              }
              else {
                tMin[j] = 1.0 + epsilon;
              }
            }
          }
          else if ((side[j] ?? ShaftPlanePosition.COPLANAR) === ShaftPlanePosition.OUTSIDE) {
            tMax[j] = -epsilon;
          }
        }
      }
    }

    if (this.referenceItem1 !== null || this.referenceItem2 !== null) {
      return ShaftPlanePosition.OVERLAP;
    }

    if (!someOut) {
      return ShaftPlanePosition.INSIDE;
    }

    for (let j = 0; j < patch.numberOfVertices; j++) {
      if (inAll[j] !== 0) {
        return ShaftPlanePosition.OVERLAP;
      }
    }

    for (let j = 0; j < patch.numberOfVertices; j++) {
      if ((tMin[j] ?? 0.0) + epsilon < (tMax[j] ?? 0.0) - epsilon) {
        return ShaftPlanePosition.OVERLAP;
      }
    }

    const ray = Ray.fromAffine(this.center1, this.center2.subtract(this.center1));
    const dist = Shaft.shaftPatchTestScratchDistance;
    dist[0] = 1.0 - epsilon;
    if (
      patch.intersect(
        ray,
        epsilon,
        dist,
        RayHitFlag.FRONT | RayHitFlag.BACK,
        hitStore,
        Shaft.NO_EXCLUSIONS,
      ) !== null
    ) {
      this.cut = true;
      return ShaftPlanePosition.OVERLAP;
    }

    return ShaftPlanePosition.OUTSIDE;
  }

  private patchIsOnOmitSet(id: number): boolean {
    for (let i = 0; i < this.numberOfGeometriesToOmit && i < Shaft.MAX_SKIP_ELEMENTS; i++) {
      if (this.patchIdsToOmit[i] === id) {
        return true;
      }
    }
    return false;
  }

  private closedGeometry(geometry: RpkGeometry): boolean {
    for (let i = 0; i < this.numberOfGeometriesToAvoidOpen && i < Shaft.MAX_SKIP_ELEMENTS; i++) {
      if (this.geometryIdsToAvoidOpening[i] === geometry.id) {
        return true;
      }
    }
    return false;
  }

  private cullPatches(patchList: Patch[] | null, culledPatchList: Patch[], epsilon: number): void {
    culledPatchList.length = 0;
    for (let i = 0; patchList !== null && i < patchList.length && !this.cut; i++) {
      const patch = patchList[i];
      if (patch === undefined || this.patchIsOnOmitSet(patch.id)) {
        continue;
      }

      const boundingBoxSide = this.boundingBoxTest(this.faceBounds.get(patch.getFaceIndex()), epsilon);
      if (
        boundingBoxSide !== ShaftPlanePosition.OUTSIDE
        && (boundingBoxSide === ShaftPlanePosition.INSIDE || this.shaftPatchTest(patch, epsilon) !== ShaftPlanePosition.OUTSIDE)
      ) {
        culledPatchList.push(patch);
      }
    }
  }

  private keep(geometry: RpkGeometry | null, candidateList: RpkGeometry[] | null, epsilon: number): void {
    if (geometry === null || candidateList === null) {
      return;
    }

    if (geometry.shaftCullGeometry && geometry.className === GeometryClassId.PATCH_SET) {
      const oldPatchSet = geometry as PatchSet;
      const newGeometry = this.createPatchSetWithPool(oldPatchSet.getPatchList(), epsilon);
      newGeometry.shaftCullGeometry = true;
      newGeometry.isDuplicate = true;
      candidateList.push(newGeometry);
    }
    else {
      candidateList.push(geometry);
    }
  }

  private shaftCullOpen(geometry: RpkGeometry | null, candidateList: RpkGeometry[] | null, strategy: ShaftCullStrategy, epsilon: number): void {
    if (geometry === null || candidateList === null) {
      return;
    }

    if (geometry.isCompound()) {
      const compound = geometry as Compound;
      this.doCulling(compound.children, candidateList, strategy, epsilon);
    }
    else {
      const geometryPatchesList = RpkGeometry.patchListReference(geometry);
      const culledPatches: Patch[] = [];
      this.cullPatches(geometryPatchesList, culledPatches, epsilon);

      if (culledPatches.length > 0) {
        const newGeometry = this.createPatchSetWithPool(culledPatches, epsilon);
        newGeometry.shaftCullGeometry = true;
        newGeometry.isDuplicate = false;
        candidateList.push(newGeometry);
      }
      culledPatches.length = 0;
    }
  }

  public cullGeometry(geometry: RpkGeometry | null, candidateList: RpkGeometry[] | null, strategy: ShaftCullStrategy, epsilon: number): void {
    if (geometry === null || candidateList === null) {
      return;
    }

    // The omit set holds patch ids and is honoured for patches by cullPatches;
    // reading a patch id from a geometry (the former reinterpret_cast of the C++
    // port) was undefined behaviour
    const side = geometry.bounded ? this.boundingBoxTest(geometry.boundingBox, epsilon) : ShaftPlanePosition.OVERLAP;
    switch (side) {
      case ShaftPlanePosition.INSIDE:
        if (strategy === ShaftCullStrategy.ALWAYS_OPEN && !this.closedGeometry(geometry)) {
          this.shaftCullOpen(geometry, candidateList, strategy, epsilon);
        }
        else {
          this.keep(geometry, candidateList, epsilon);
        }
        break;
      case ShaftPlanePosition.OVERLAP:
        if (this.closedGeometry(geometry)) {
          this.keep(geometry, candidateList, epsilon);
        }
        else {
          this.shaftCullOpen(geometry, candidateList, strategy, epsilon);
        }
        break;
      default:
        break;
    }
  }

  public doCulling(world: RpkGeometry[] | null, candidateList: RpkGeometry[] | null, strategy: ShaftCullStrategy, epsilon: number): void {
    if (candidateList === null) {
      return;
    }
    for (let i = 0; world !== null && i < world.length && !this.cut; i++) {
      this.cullGeometry(world[i] ?? null, candidateList, strategy, epsilon);
    }
  }
}
