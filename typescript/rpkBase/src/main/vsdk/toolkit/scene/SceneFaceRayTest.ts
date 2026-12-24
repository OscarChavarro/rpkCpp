import type { Ray } from "@vitral/base/vsdk/toolkit/environment/geometry/element/Ray";
import { PlanarFace } from "@vitral/base/vsdk/toolkit/environment/geometry/element/PlanarFace";
import type { PlanarFaceTable } from "@vitral/base/vsdk/toolkit/environment/geometry/element/PlanarFaceTable";
import type { BinnedSahSpatialIndex } from "@vitral/base/vsdk/toolkit/environment/geometry/spatialIndex/BinnedSahSpatialIndex";
import type { PreparedScene } from "@vitral/base/vsdk/toolkit/environment/scene/PreparedScene";
import type { RayExclusionSet } from "../environment/geometry/elements/RayExclusionSet";
import { RayHitFlag } from "../environment/geometry/elements/RayHitFlag";
import type { RpkRayHit } from "../environment/geometry/elements/RpkRayHit";
import type { Scene } from "./Scene";

/**
RenderPark's exact face test as the range test of a VITRAL SceneRayQuery:
primitive i is face i of the scene's face table, with the
answer of Patch.intersect on the original ray, flags and exclusions, so an
index answer is decided by the same arithmetic as the voxel grid's, the
exclusions included (a face below an excluded geometry is rejected by its
face-index range, plan decision D5).

The faces are read from a PlanarFaceTable, in the order of
PreparedScene.getPrimitiveAt, not from their patches: the patch
is visited only by the few rays that cross its face, to look for it in the
exclusions, and the hit record is filled once, with the final hit, by
storeHit.

One object per query.
*/
export class SceneFaceRayTest implements BinnedSahSpatialIndex.RangeTest, PlanarFaceTable.Filter {
  // The accepted hit of the query in course (cpp: a member of the test). Every
  // query of a realm ends, storeHit included, before the next one starts
  private static readonly accepted = new PlanarFace.RayHit();

  private readonly scene: Scene;
  private readonly preparedScene: PreparedScene;
  private readonly faces: PlanarFaceTable;
  private readonly ray: Ray;
  private readonly acceptFront: boolean;
  private readonly acceptBack: boolean;
  private readonly exclusions: RayExclusionSet;

  public constructor(
    inScene: Scene,
    inPreparedScene: PreparedScene,
    inFaces: PlanarFaceTable,
    inRay: Ray,
    inHitFlags: number,
    inExclusions: RayExclusionSet
  ) {
    this.scene = inScene;
    this.preparedScene = inPreparedScene;
    this.faces = inFaces;
    this.ray = inRay;
    this.acceptFront = (inHitFlags & RayHitFlag.FRONT) !== 0;
    this.acceptBack = (inHitFlags & RayHitFlag.BACK) !== 0;
    this.exclusions = inExclusions;
  }

  /** See SceneRayQuery.closestHitInRanges */
  public testRange(
    first: number,
    count: number,
    minimumT: number,
    inOutBestT: number[],
    anyHit: boolean,
    position: number[]
  ): boolean {
    const face = this.faces.rangeHit(first, count, this.ray.getOrigin(), this.ray.getDirection(),
      this.acceptFront, this.acceptBack, minimumT, inOutBestT, anyHit, this, SceneFaceRayTest.accepted);
    if (face < 0) {
      return false;
    }
    position[0] = face;
    return true;
  }

  /** Whether a face of the table is included (cpp: a lambda of testRange) */
  public accepts(face: number): boolean {
    const primitive = this.preparedScene.getPrimitiveAt(face);
    return !this.exclusions.excludesFace(primitive) && !this.exclusions.excludesPatch(this.scene.getFace(primitive));
  }

  /** Fills in the hit record of the face the query answered */
  public storeHit(primitive: number, hitStore: RpkRayHit): void {
    this.scene.getFace(primitive).recordHit(SceneFaceRayTest.accepted, hitStore);
  }
}
