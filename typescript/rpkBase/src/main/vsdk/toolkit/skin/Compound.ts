import { Ray } from "@vitral/base/vsdk/toolkit/environment/geometry/element/Ray";
import { RpkGeometry } from "./RpkGeometry";
import { GeometryClassId } from "./GeometryClassId";
import type { RayExclusionSet } from "../environment/geometry/elements/RayExclusionSet";
import type { RpkRayHit } from "../environment/geometry/elements/RpkRayHit";

export class Compound extends RpkGeometry {
  public children: RpkGeometry[] | null;

  public constructor(geometryList: RpkGeometry[] | null, epsilon: number) {
    super(GeometryClassId.COMPOUND);
    this.children = geometryList;
    this.boundingBox = RpkGeometry.listBounds(this.children, this.boundingBox);
    this.boundingBox = this.boundingBox.expandedByRelativeMargin(1e-4, epsilon);
    this.bounded = true;
  }

  public override destroy(): void {
    if (this.children !== null) {
      this.children = null;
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

    return RpkGeometry.listDiscretizationIntersect(
      this.children,
      ray,
      minimumDistance,
      maximumDistance,
      hitFlags,
      hitStore,
      exclusions,
      epsilon
    );
  }
}
