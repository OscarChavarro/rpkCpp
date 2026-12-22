import { Numeric } from "../../environment/geometry/elements/Numeric";
import { Ray } from "@vitral/base/vsdk/toolkit/environment/geometry/element/Ray";
import { RayHitFlag } from "../../environment/geometry/elements/RayHitFlag";
import { Patch } from "../../environment/geometry/elements/Patch";
import type { RayExclusionSet } from "../../environment/geometry/elements/RayExclusionSet";
import { RpkRayHit } from "../../environment/geometry/elements/RpkRayHit";

export class ShadowCache {
  private static readonly MAX_CACHE = 5;
  private readonly patchCache: Array<Patch | null>;
  private numberOfCachedPatches: number;

  public constructor() {
    this.numberOfCachedPatches = 0;
    this.patchCache = new Array<Patch | null>(ShadowCache.MAX_CACHE).fill(null);
  }

  public cacheHit(ray: Ray, distance: number[], hitStore: RpkRayHit, exclusions: RayExclusionSet, epsilon: number): RpkRayHit | null {
    for (let i = 0; i < this.numberOfCachedPatches; i++) {
      if (this.patchCache[i] === null) {
        continue;
      }
      const hit = (this.patchCache[i] as Patch).intersect(
        ray,
        epsilon * (distance[0] ?? 0.0),
        distance,
        RayHitFlag.FRONT | RayHitFlag.ANY,
        hitStore,
        exclusions,
      );
      if (hit !== null) {
        return hit;
      }
    }
    return null;
  }

  public addToShadowCache(patch: Patch): void {
    this.patchCache[this.numberOfCachedPatches % ShadowCache.MAX_CACHE] = patch;
    if (this.numberOfCachedPatches < ShadowCache.MAX_CACHE) {
      this.numberOfCachedPatches++;
    }
  }
}
