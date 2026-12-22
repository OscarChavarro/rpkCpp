import { Logger as VsdkLogger } from "@vitral/base/vsdk/toolkit/common/logging/Logger";
import { Ray } from "@vitral/base/vsdk/toolkit/environment/geometry/element/Ray";
import { RayHitFlag } from "../environment/geometry/elements/RayHitFlag";
import { AxisAlignedBoundingBox } from "@vitral/base/vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/AxisAlignedBoundingBox";
import { GeometryClassId } from "./GeometryClassId";
import type { RpkElement } from "../environment/geometry/elements/RpkElement";
import { ExcludableGeometry } from "../environment/geometry/elements/ExcludableGeometry";
import type { Patch } from "../environment/geometry/elements/Patch";
import type { RayExclusionSet } from "../environment/geometry/elements/RayExclusionSet";
import type { RpkRayHit } from "../environment/geometry/elements/RpkRayHit";
import type { PatchSet } from "./PatchSet";
import type { MeshSurface } from "./MeshSurface";
import type { Compound } from "./Compound";

export class RpkGeometry extends ExcludableGeometry {
  // Geometries alive, counted as the C++ port of RenderPark always did:
  // incremented when a geometry is built and again when it is cloned,
  // decremented when it is destroyed. A clone takes it as its id
  private static numberOfGeometries = 0;
  public static nextGeometryId = 0;

  // Interval [firstFaceIndex, lastFaceIndex] of Patch.getFaceIndex() values
  // of the patches below this geometry. Scene.buildFaceTable() numbers the
  // faces depth-first over the cluster hierarchy, so every geometry of that
  // hierarchy covers a contiguous interval. Empty (first > last) until the
  // face table is built.
  private firstFaceIndex: number;
  private lastFaceIndex: number;

  public id: number;
  public boundingBox: AxisAlignedBoundingBox;
  public radianceData: RpkElement | null;
  public itemCount: number;
  public bounded: boolean;
  public shaftCullGeometry: boolean;
  public isDuplicate: boolean;
  public className: number;

  public constructor();
  public constructor(inClassName: number);
  public constructor(inClassName?: number) {
    super();
    this.firstFaceIndex = 0;
    this.lastFaceIndex = -1;
    if (inClassName === undefined) {
      this.id = 0;
      this.boundingBox = AxisAlignedBoundingBox.empty();
      this.radianceData = null;
      this.itemCount = 0;
      this.bounded = false;
      this.isDuplicate = false;
      this.className = GeometryClassId.UNDEFINED;
      this.shaftCullGeometry = false;
      return;
    }

    RpkGeometry.numberOfGeometries++;
    this.id = RpkGeometry.nextGeometryId;
    RpkGeometry.nextGeometryId++;
    this.className = inClassName;
    this.isDuplicate = false;
    this.bounded = false;
    this.shaftCullGeometry = false;
    this.radianceData = null;
    this.itemCount = 0;
    this.boundingBox = AxisAlignedBoundingBox.empty();
  }

  public destroy(): void {
    if (this.radianceData !== null && !this.isDuplicate) {
      this.radianceData = null;
    }
  }

  public getBoundingBox(): AxisAlignedBoundingBox {
    return this.boundingBox;
  }

  public static destroy(geometry: RpkGeometry | null): void {
    if (geometry === null) {
      return;
    }
    geometry.destroy();
    RpkGeometry.numberOfGeometries--;
  }

  public isCompound(): boolean {
    return this.className === GeometryClassId.COMPOUND;
  }

  public getFirstFaceIndex(): number {
    return this.firstFaceIndex;
  }

  public getLastFaceIndex(): number {
    return this.lastFaceIndex;
  }

  /**
  Records the interval of face indices covered by this geometry. Called by
  Scene.buildFaceTable() only; an empty interval is first > last
  */
  public setFaceIndexRange(first: number, last: number): void {
    this.firstFaceIndex = first;
    this.lastFaceIndex = last;
  }

  private static cloneGeometryList(input: RpkGeometry[] | null): RpkGeometry[] {
    const output: RpkGeometry[] = [];
    for (let i = 0; input !== null && i < input.length; i++) {
      output.push(input[i]!);
    }
    return output;
  }

  public static primitiveListCopy(geometry: RpkGeometry): RpkGeometry[] | null {
    if (geometry.isCompound()) {
      const comp = geometry as unknown as Compound;
      return RpkGeometry.cloneGeometryList(comp.children);
    }
    return null;
  }

  public static patchListReference(geometry: RpkGeometry): Patch[] | null {
    if (geometry.className === GeometryClassId.SURFACE_MESH) {
      return ((geometry as unknown) as MeshSurface).faces;
    }
    if (geometry.className === GeometryClassId.PATCH_SET) {
      return ((geometry as unknown) as PatchSet).getPatchList();
    }
    return null;
  }

  public clone(epsilon: number): RpkGeometry {
    if (this.className !== GeometryClassId.PATCH_SET) {
      VsdkLogger.reportMessage(this, VsdkLogger.FATAL_ERROR, "duplicateIfPatchSet", "this should not happen");
    }

    const PatchSetClass = require("./PatchSet").PatchSet as { new(input: Patch[] | null, epsilon: number): PatchSet };
    const newPatchSet = new PatchSetClass(RpkGeometry.patchListReference(this), epsilon);

    newPatchSet.id = RpkGeometry.numberOfGeometries;
    newPatchSet.boundingBox = this.boundingBox;
    newPatchSet.radianceData = this.radianceData;
    newPatchSet.itemCount = this.itemCount;
    newPatchSet.bounded = this.bounded;
    newPatchSet.shaftCullGeometry = this.shaftCullGeometry;
    newPatchSet.className = this.className;
    newPatchSet.isDuplicate = true;
    newPatchSet.setFaceIndexRange(this.firstFaceIndex, this.lastFaceIndex);

    RpkGeometry.numberOfGeometries++;
    return newPatchSet as unknown as RpkGeometry;
  }

  public discretizationIntersectPreTest(
    ray: Ray,
    minimumDistance: number,
    maximumDistance: number[],
    exclusions: RayExclusionSet,
    epsilon: number
  ): boolean {
    if (exclusions.excludesGeometry(this)) {
      return false;
    }

    if (this.bounded) {
      // Check ray/bounding volume intersection
      const vTmp = ray.getOrigin().add(ray.getDirection().multiply(minimumDistance));
      if (!this.boundingBox.containsPointWithTolerance(vTmp, 0.0)) {
        const tMinimum = [minimumDistance];
        const tMaximum = [maximumDistance[0]!];
        if (!this.boundingBox.clipRaySegment(ray, tMinimum, tMaximum, epsilon)) {
          return false;
        }
      }
    }

    return true;
  }

  public discretizationIntersect(
    ray: Ray,
    minimumDistance: number,
    maximumDistance: number[],
    hitFlags: number,
    hitStore: RpkRayHit | null,
    exclusions: RayExclusionSet,
    epsilon: number
  ): RpkRayHit | null {
    if (!this.discretizationIntersectPreTest(ray, minimumDistance, maximumDistance, exclusions, epsilon)) {
      return null;
    }

    if (this.className === GeometryClassId.SURFACE_MESH) {
      return ((this as unknown) as MeshSurface).discretizationIntersect(ray, minimumDistance, maximumDistance, hitFlags, hitStore, exclusions, epsilon);
    }
    if (this.className === GeometryClassId.COMPOUND) {
      return ((this as unknown) as Compound).discretizationIntersect(ray, minimumDistance, maximumDistance, hitFlags, hitStore, exclusions, epsilon);
    }
    if (this.className === GeometryClassId.PATCH_SET) {
      return ((this as unknown) as PatchSet).discretizationIntersect(ray, minimumDistance, maximumDistance, hitFlags, hitStore, exclusions, epsilon);
    }
    return null;
  }

  public static listDiscretizationIntersect(
    geometryList: RpkGeometry[] | null,
    ray: Ray,
    minimumDistance: number,
    maximumDistance: number[],
    hitFlags: number,
    hitStore: RpkRayHit | null,
    exclusions: RayExclusionSet,
    epsilon: number
  ): RpkRayHit | null {
    let hit: RpkRayHit | null = null;

    for (let i = 0; geometryList !== null && i < geometryList.length; i++) {
      const h = geometryList[i]!.discretizationIntersect(ray, minimumDistance, maximumDistance, hitFlags, hitStore, exclusions, epsilon);
      if (h !== null) {
        if ((hitFlags & RayHitFlag.ANY) !== 0) {
          return h;
        }
        hit = h;
      }
    }
    return hit;
  }

  /**
  Box enclosing the given box and the boxes of the geometries in the list.
  C++ updates the box through its pointer; the immutable box of the
  TypeScript port is passed in and returned
  */
  public static listBounds(geometryList: RpkGeometry[] | null, boundingBox: AxisAlignedBoundingBox): AxisAlignedBoundingBox {
    for (let i = 0; geometryList !== null && i < geometryList.length; i++) {
      boundingBox = boundingBox.enclosing(geometryList[i]!.boundingBox);
    }
    return boundingBox;
  }

  public static patchListIntersect(
    patchList: Patch[] | null,
    ray: Ray,
    minimumDistance: number,
    maximumDistance: number[],
    hitFlags: number,
    hitStore: RpkRayHit | null,
    exclusions: RayExclusionSet
  ): RpkRayHit | null {
    let hit: RpkRayHit | null = null;
    for (let i = 0; patchList !== null && i < patchList.length; i++) {
      const h = patchList[i]!.intersect(ray, minimumDistance, maximumDistance, hitFlags, hitStore, exclusions);
      if (h !== null) {
        if ((hitFlags & RayHitFlag.ANY) !== 0) {
          return h;
        }
        hit = h;
      }
    }
    return hit;
  }

  /**
  Box enclosing the given box and the patches in the list (in and out as in
  listBounds)
  */
  protected static patchListBounds(patchList: Patch[] | null, boundingBox: AxisAlignedBoundingBox): AxisAlignedBoundingBox {
    let currentPatchBoundingBox = AxisAlignedBoundingBox.empty();

    for (let i = 0; patchList !== null && i < patchList.length; i++) {
      currentPatchBoundingBox = patchList[i]!.computeBounds();
      boundingBox = boundingBox.enclosing(currentPatchBoundingBox);
    }

    return boundingBox;
  }
}
