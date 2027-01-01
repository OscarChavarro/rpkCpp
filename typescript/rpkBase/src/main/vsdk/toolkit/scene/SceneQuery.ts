import { ArrayList } from "@vitral/base/java/util/ArrayList";
import { Vector3Dd } from "@vitral/base/vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd";
import { Ray } from "@vitral/base/vsdk/toolkit/environment/geometry/element/Ray";
import type { RayExclusionSet } from "../environment/geometry/elements/RayExclusionSet";
import { RayHitFlag } from "../environment/geometry/elements/RayHitFlag";
import type { RpkRayHit } from "../environment/geometry/elements/RpkRayHit";
import type { ArrayAllocator } from "@vitral/base/vsdk/toolkit/common/memoryManagement/ArrayAllocator";
import { HeapArrayAllocator } from "@vitral/base/vsdk/toolkit/common/memoryManagement/HeapArrayAllocator";
import { Logger as VsdkLogger } from "@vitral/base/vsdk/toolkit/common/logging/Logger";
import { PlanarFaceTable, type PlanarFaceTableArrays } from "@vitral/base/vsdk/toolkit/environment/geometry/element/PlanarFaceTable";
import { SpatialGroupTree } from "@vitral/base/vsdk/toolkit/environment/geometry/spatialIndex/SpatialGroupTree";
import { SpatialIndexWorkspace } from "@vitral/base/vsdk/toolkit/environment/geometry/spatialIndex/SpatialIndexWorkspace";
import type { RenderRayStatistics } from "@vitral/base/vsdk/toolkit/mathCore/statistics/RenderRayStatistics";
import { PreparedScene, type PreparedSceneArrays } from "@vitral/base/vsdk/toolkit/environment/scene/PreparedScene";
import { SceneIndexMethod } from "@vitral/base/vsdk/toolkit/environment/scene/SceneIndexMethod";
import { SceneRayQuery } from "@vitral/base/vsdk/toolkit/environment/scene/SceneRayQuery";
import type { AxisAlignedBoundingBox } from "@vitral/base/vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/AxisAlignedBoundingBox";
import type { Compound } from "../environment/geometry/patchHierarchy/Compound";
import { RpkGeometry } from "../environment/geometry/patchHierarchy/RpkGeometry";
import { SceneAccelerationMethod } from "./SceneAccelerationMethod";
import { SceneFaceRayTest } from "./SceneFaceRayTest";
import type { Scene } from "./Scene";

/**
The flat arrays of a WALD2007 SceneQuery (describe), from which attach makes
the query of another realm
*/
export type SceneQueryArrays = {
  readonly preparedScene: PreparedSceneArrays;
  readonly faces: PlanarFaceTableArrays;
};

function boxValues(box: AxisAlignedBoundingBox, values: number[]): void {
  values[0] = box.getMin().x();
  values[1] = box.getMin().y();
  values[2] = box.getMin().z();
  values[3] = box.getMax().x();
  values[4] = box.getMax().y();
  values[5] = box.getMax().z();
}

/**
Adds the members of a geometry of the cluster hierarchy to its group, in the
order the legacy grid visits them: the children of a compound, the patches
(as their face indices) of any other geometry
*/
function addMembers(tree: SpatialGroupTree, group: number, geometry: RpkGeometry): void {
  if (geometry.isCompound()) {
    const children = (geometry as unknown as Compound).children;
    for (let i = 0; children !== null && i < children.length; i++) {
      const child = children[i]!;
      const box = [0, 0, 0, 0, 0, 0];
      boxValues(child.boundingBox, box);
      addMembers(tree, tree.addGroup(group, child.bounded ? box : null), child);
    }
    return;
  }
  const patches = RpkGeometry.patchListReference(geometry);
  for (let i = 0; patches !== null && i < patches.length; i++) {
    tree.addPrimitive(group, patches[i]!.getFaceIndex());
  }
}

/**
The scene's visibility query: the nearest (or, with RayHitFlag.ANY, some)
face that a ray hits within an interval, through the spatial index chosen by
a SceneAccelerationMethod. Faces are the entries of the scene's face table;
the exact face test, flags and exclusions are RenderPark's Patch.intersect
for every method, so the methods differ only in which faces they test.
An ANY query may return another blocker with each method; its visibility
answer is the same.

Shared, read-only after construction: intersect writes only to the hit
record and the workspace it is given. Built after the face table; a change
of the scene geometry requires a new query.

This class is the adapter between the RenderPark scene and the geometric
kernel of VITRAL: it bakes the face table into a PreparedScene and a table of
their planes and vertices (PlanarFaceTable), and asks its
questions with SceneRayQuery. Primitive i is face i, and i is also its opaque
material index: the material is the one of that face.

TypeScript adaptation: the tables of a WALD2007 query can be built in shared
memory (an allocator given to the constructor), described as flat arrays
(describe) and attached by a worker thread over the same arrays (attach),
which then traverses the very index of the main thread.
*/
export class SceneQuery {
  private readonly scene: Scene;
  private readonly method: SceneAccelerationMethod;
  private readonly preparedScene: PreparedScene;
  private readonly faces: PlanarFaceTable;

  /**
  @param inArrayAllocator allocator of the tables and of the arrays of a
  WALD2007 index (the heap when omitted; a SharedArrayAllocator for a query the
  workers attach)
  @param arrays the tables, when they are attached instead of built
  */
  public constructor(
    inScene: Scene,
    inMethod: SceneAccelerationMethod,
    inArrayAllocator: ArrayAllocator = HeapArrayAllocator.getInstance(),
    arrays: SceneQueryArrays | null = null
  ) {
    this.scene = inScene;
    this.method = inMethod;
    if (arrays !== null) {
      this.preparedScene = PreparedScene.attach(arrays.preparedScene);
      this.faces = PlanarFaceTable.attach(arrays.faces);
      return;
    }
    this.preparedScene = new PreparedScene();
    this.faces = new PlanarFaceTable();
    this.prepare(inArrayAllocator);
  }

  /**
  A WALD2007 query over the tables and the index of another realm's query,
  from the flat arrays of its describe: the same traversal, without building
  them. The scene's face table must be the one of the described query.
  */
  public static attach(inScene: Scene, arrays: SceneQueryArrays): SceneQuery {
    if (arrays.preparedScene.index.numberOfPrimitives !== inScene.getNumberOfFaces()) {
      VsdkLogger.reportMessage(null, VsdkLogger.FATAL_ERROR, "SceneQuery::attach",
        "The index arrays are not those of the scene's face table");
    }
    return new SceneQuery(inScene, SceneAccelerationMethod.WALD2007_ACCELERATION,
      HeapArrayAllocator.getInstance(), arrays);
  }

  /**
  The flat arrays of a WALD2007 query, for attach: in shared memory when the
  query was built with a SharedArrayAllocator (inArrayAllocator is for the
  copies of an index that was not); null for the other methods (their query is
  built by every thread)
  */
  public describe(inArrayAllocator: ArrayAllocator): SceneQueryArrays | null {
    const preparedScene = this.preparedScene.describe(inArrayAllocator);
    return preparedScene === null ? null : { preparedScene, faces: this.faces.describe() };
  }

  public destroy(): void {
  }

  /**
  Bakes the faces and the index of the method. The boxes of the faces are padded
  by the face tolerance plus a relative margin, so that each contains every point
  the face test may accept; the grid gets the unpadded boxes (it pads them as
  RenderPark's grid did) and the cluster hierarchy as its tree of groups.
  */
  private prepare(inArrayAllocator: ArrayAllocator): void {
    const faceBounds = this.scene.getFaceBounds()!;
    const numberOfFaces = faceBounds.getNumberOfFaces();
    const box = [0, 0, 0, 0, 0, 0];

    for (let i = 0; i < numberOfFaces; i++) {
      const bounds = faceBounds.get(i);
      const extent = bounds.maxExtent();
      const tolerance = this.scene.getFace(i).getTolerance();
      boxValues(bounds, box);
      for (let axis = 0; axis < 3; axis++) {
        const magnitude = globalThis.Math.max(globalThis.Math.abs(box[axis]!), globalThis.Math.abs(box[axis + 3]!));
        const padding = tolerance + 1e-4 * extent + 1e-5 * magnitude;
        box[axis]! -= padding;
        box[axis + 3]! += padding;
      }
      this.preparedScene.addPrimitive(0, box, i);
    }

    if (this.method === SceneAccelerationMethod.VOXEL_ACCELERATION) {
      const rawBoxes = new ArrayList<number>(6 * numberOfFaces);
      for (let i = 0; i < numberOfFaces; i++) {
        boxValues(faceBounds.get(i), box);
        for (let k = 0; k < 6; k++) {
          rawBoxes.add(box[k]!);
        }
      }
      const root = this.scene.clusteredRootGeometry as RpkGeometry;
      const rootBox = [0, 0, 0, 0, 0, 0];
      boxValues(root.boundingBox, rootBox);
      const tree = new SpatialGroupTree(rawBoxes, rootBox);
      addMembers(tree, 0, root);
      this.preparedScene.buildGridIndex(tree);
    }
    else {
      this.preparedScene.buildIndex(this.method === SceneAccelerationMethod.WALD2007_ACCELERATION
        ? SceneIndexMethod.WALD2007_BINNED_SAH : SceneIndexMethod.BRUTE_FORCE, inArrayAllocator);
    }
    // In the order of the leaves, so a leaf is a range of the table
    for (let i = 0; i < numberOfFaces; i++) {
      this.faces.addFace(this.scene.getFace(this.preparedScene.getPrimitiveAt(i)).getFace());
    }
    this.faces.close(inArrayAllocator);
  }

  /** The option name of a method: voxel, wald2007, bruteforce */
  public static methodName(method: SceneAccelerationMethod): string {
    switch (method) {
      case SceneAccelerationMethod.VOXEL_ACCELERATION:
        return "voxel";
      case SceneAccelerationMethod.WALD2007_ACCELERATION:
        return "wald2007";
      case SceneAccelerationMethod.BRUTE_FORCE_ACCELERATION:
        return "bruteforce";
    }
    return "unknown";
  }

  /**
  The method of an option name, written to method[0]; false when the name is
  none of them
  */
  public static methodFromName(name: string | null, method: SceneAccelerationMethod[]): boolean {
    const METHODS = [
      SceneAccelerationMethod.VOXEL_ACCELERATION,
      SceneAccelerationMethod.WALD2007_ACCELERATION,
      SceneAccelerationMethod.BRUTE_FORCE_ACCELERATION
    ];
    if (name === null) {
      return false;
    }
    for (let i = 0; i < 4; i++) {
      if (name === SceneQuery.methodName(METHODS[i]!)) {
        method[0] = METHODS[i]!;
        return true;
      }
    }
    return false;
  }

  public getMethod(): SceneAccelerationMethod {
    return this.method;
  }

  public getPreparedScene(): PreparedScene {
    return this.preparedScene;
  }

  /**
  As RenderPark's VoxelGrid.gridIntersect: returns hitStore filled with the
  accepted hit and sets maximumDistance[0] to its distance, or returns null
  and leaves both unchanged when no face is hit in
  [minimumDistance, maximumDistance[0]]
  */
  public intersect(
    ray: Ray,
    minimumDistance: number,
    maximumDistance: number[],
    hitFlags: number,
    hitStore: RpkRayHit,
    exclusions: RayExclusionSet,
    workspace: SceneQueryWorkspace
  ): RpkRayHit | null {
    const test = new SceneFaceRayTest(this.scene, this.preparedScene, this.faces, ray, hitFlags, exclusions);
    const indexRay = Ray.fromAffine(ray.getOrigin(), ray.getDirection());
    const indexWorkspace = workspace.getIndexWorkspace()!;
    const result = (hitFlags & RayHitFlag.ANY) !== 0
      ? SceneRayQuery.anyHitInRanges(this.preparedScene, indexRay, minimumDistance, maximumDistance[0]!, test, indexWorkspace)
      : SceneRayQuery.closestHitInRanges(this.preparedScene, indexRay, minimumDistance, maximumDistance[0]!, test, indexWorkspace);
    if (!result.hasHit()) {
      return null;
    }
    test.storeHit(result.getPrimitive(), hitStore);
    maximumDistance[0] = result.getParameter();
    return hitStore;
  }
}

/**
Per-query scratch of a SceneQuery: the workspace of its index and optional ray
statistics, where RayTools counts the rays traced with this workspace.

Workspace: mutable, owned by one caller and passed explicitly on every
SceneQuery.intersect call.
*/
export class SceneQueryWorkspace {
  private readonly indexWorkspace: SpatialIndexWorkspace | null;
  private rayStatistics: RenderRayStatistics | null; // Optional, owned by the caller

  public constructor(query: SceneQuery) {
    this.indexWorkspace = new SpatialIndexWorkspace(query.getPreparedScene().getWorkspaceSize());
    this.rayStatistics = null;
  }

  public getIndexWorkspace(): SpatialIndexWorkspace | null {
    return this.indexWorkspace;
  }

  public setRayStatistics(statistics: RenderRayStatistics | null): void {
    this.rayStatistics = statistics;
  }

  public getRayStatistics(): RenderRayStatistics | null {
    return this.rayStatistics;
  }
}
