import { Ray } from "@vitral/base/vsdk/toolkit/environment/geometry/element/Ray";
import { AxisAlignedBoundingBox } from "@vitral/base/vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/AxisAlignedBoundingBox";
import { RpkGeometry } from "./RpkGeometry";
import { GeometryClassId } from "./GeometryClassId";
import type { Patch } from "../environment/geometry/elements/Patch";
import type { RayExclusionSet } from "../environment/geometry/elements/RayExclusionSet";
import type { RpkRayHit } from "../environment/geometry/elements/RpkRayHit";

export class PatchSet extends RpkGeometry {
  private patchList: Patch[] | null;
  private memoryPoolManaged: boolean;

  /**
  A set of the given patches. Without patchBounds the bounds are computed
  from the patches' vertices; with it, it must be the union of the patch
  boxes the caller already has (for instance from the scene's
  FaceBoundsTable)
  */
  public constructor(input: Patch[] | null, epsilon: number);
  public constructor(input: Patch[] | null, patchBounds: AxisAlignedBoundingBox, epsilon: number);
  public constructor(input: Patch[] | null, patchBoundsOrEpsilon: AxisAlignedBoundingBox | number, epsilonArgument?: number) {
    super(GeometryClassId.PATCH_SET);
    this.memoryPoolManaged = false;
    this.patchList = [];
    for (let i = 0; input !== null && i < input.length; i++) {
      const patch = input[i];
      if (patch !== undefined) {
        this.patchList.push(patch);
      }
    }

    let epsilon: number;
    if (typeof patchBoundsOrEpsilon === "number") {
      epsilon = patchBoundsOrEpsilon;
      this.boundingBox = RpkGeometry.patchListBounds(this.getPatchList(), this.boundingBox);
    }
    else {
      epsilon = epsilonArgument!;
      this.boundingBox = this.boundingBox.enclosing(patchBoundsOrEpsilon);
    }
    this.boundingBox = this.boundingBox.expandedByRelativeMargin(1e-4, epsilon);
    this.bounded = true;
  }

  public override destroy(): void {
    if (this.patchList !== null) {
      this.patchList = null;
    }
    super.destroy();
  }

  public override discretizationIntersect(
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

    return RpkGeometry.patchListIntersect(this.patchList, ray, minimumDistance, maximumDistance, hitFlags, hitStore, exclusions);
  }

  public getPatchList(): Patch[] | null {
    return this.patchList;
  }

  public isMemoryPoolManaged(): boolean {
    return this.memoryPoolManaged;
  }

  public setMemoryPoolManaged(value: boolean): void {
    this.memoryPoolManaged = value;
  }
}
