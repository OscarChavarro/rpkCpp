import type { WorkerTransferValue } from "@vitral/base/java/concurrent/WorkerProtocol";
import { SharedArrayAllocator } from "@vitral/base/vsdk/toolkit/common/memoryManagement/SharedArrayAllocator";
import { SharedRegion } from "@vitral/base/vsdk/toolkit/common/memoryManagement/SharedRegion";
import type { Ray } from "@vitral/base/vsdk/toolkit/environment/geometry/element/Ray";
import type { GalerkinRayExclusions } from "@vitral/base/vsdk/toolkit/render/globalIllumination/galerkin/shaftCulling/GalerkinRayExclusions";
import { GalerkinVisibilityQuery } from "@vitral/base/vsdk/toolkit/render/globalIllumination/galerkin/shaftCulling/GalerkinVisibilityQuery";
import { GalerkinVisibilityWorkspace } from "@vitral/base/vsdk/toolkit/render/globalIllumination/galerkin/shaftCulling/GalerkinVisibilityWorkspace";
import type { Patch } from "../environment/geometry/elements/Patch";
import { RayExclusionSet } from "../environment/geometry/elements/RayExclusionSet";
import { RayHitFlag } from "../environment/geometry/elements/RayHitFlag";
import { RpkRayHit } from "../environment/geometry/elements/RpkRayHit";
import type { RpkGeometry } from "../environment/geometry/patchHierarchy/RpkGeometry";
import type { Scene } from "../scene/Scene";
import { SceneQueryWorkspace } from "../scene/SceneQuery";
import { SharedSceneInput, type SharedSceneInputData } from "../scene/SharedSceneInput";

/**
The workspace of a GalerkinSceneVisibility: a SceneQueryWorkspace of its own,
or none, standing for the scene's own workspace (the one of the serial
solver).

Workspace: mutable, owned by one thread at a time.
*/
export class GalerkinSceneVisibilityWorkspace extends GalerkinVisibilityWorkspace {
  private readonly sceneQueryWorkspace: SceneQueryWorkspace | null; // Null for the scene's own

  public constructor(inSceneQueryWorkspace: SceneQueryWorkspace | null) {
    super();
    this.sceneQueryWorkspace = inSceneQueryWorkspace;
  }

  /** null when the workspace stands for the scene's own */
  public getSceneQueryWorkspace(): SceneQueryWorkspace | null {
    return this.sceneQueryWorkspace;
  }
}

/**
RenderPark's implementation of the Galerkin visibility query: the scene's
SceneQuery, with the face table of the solver being the scene's face table
(face i of one is face i of the other). Exclusions by face index become the
RayExclusionSet of the scene's faces, so the query tests exactly what it
tested before the solver was decoupled from the scene.

Shared, read-only after construction: it reads the scene's query at each
call, so it serves for as long as the scene lives.

TypeScript, parallel Jacobi: the query describes its scene as the shared
scene input (SharedSceneInput), and every worker makes its own query over
the scene it restores from it (restoreForWorker).
*/
export class GalerkinSceneVisibility extends GalerkinVisibilityQuery {
  private readonly scene: Scene;

  public constructor(inScene: Scene) {
    super();
    this.scene = inScene;
  }

  /** A workspace standing for the scene's own */
  public static newSceneWorkspace(): GalerkinVisibilityWorkspace {
    return new GalerkinSceneVisibilityWorkspace(null);
  }

  public newWorkspace(): GalerkinVisibilityWorkspace {
    return new GalerkinSceneVisibilityWorkspace(new SceneQueryWorkspace(this.scene.getSceneQuery()!));
  }

  public anyFrontFaceHit(
    ray: Ray,
    minimumDistance: number,
    maximumDistance: number[],
    exclusions: GalerkinRayExclusions,
    workspace: GalerkinVisibilityWorkspace,
  ): number {
    // Only GalerkinSceneVisibility creates the workspaces it is given
    const sceneWorkspace = workspace as GalerkinSceneVisibilityWorkspace;
    let sceneQueryWorkspace = sceneWorkspace.getSceneQueryWorkspace();
    if (sceneQueryWorkspace === null) {
      sceneQueryWorkspace = this.scene.getSceneQueryWorkspace()!;
    }

    // The two classes exclude the same number of faces (MAX_EXCLUDED_PATCHES)
    const face: Array<Patch | null> = [];
    for (let i = 0; i < RayExclusionSet.MAX_EXCLUDED_PATCHES; i++) {
      const faceIndex = exclusions.getExcludedFace(i);
      face.push(faceIndex >= 0 ? this.scene.getFace(faceIndex) : null);
    }
    const sceneExclusions = new RayExclusionSet(
      face[0] ?? null,
      face[1] ?? null,
      face[2] ?? null,
      face[3] ?? null,
      null,
      exclusions.getExcludedFirstFace1(),
      exclusions.getExcludedLastFace1(),
      null,
      exclusions.getExcludedFirstFace2(),
      exclusions.getExcludedLastFace2(),
    );

    const hit = this.scene.getSceneQuery()!.intersect(
      ray,
      minimumDistance,
      maximumDistance,
      RayHitFlag.FRONT | RayHitFlag.ANY,
      GalerkinSceneVisibility.hitStore,
      sceneExclusions,
      sceneQueryWorkspace,
    );
    return hit !== null ? hit.getPatch()!.getFaceIndex() : -1;
  }

  /** The scene of the query, as shared scene input */
  public override describeForWorkers(epsilon: number): WorkerTransferValue | null {
    const nodeNumbers = new Map<RpkGeometry, number>();
    return SharedSceneInput.capture(
      this.scene,
      new SharedArrayAllocator(new SharedRegion()),
      nodeNumbers,
      epsilon,
    ) as unknown as WorkerTransferValue;
  }

  /** Worker side of describeForWorkers: the query over the restored scene */
  public static restoreForWorker(description: WorkerTransferValue, _epsilon: number): GalerkinVisibilityQuery {
    return new GalerkinSceneVisibility(SharedSceneInput.restore(description as unknown as SharedSceneInputData, []));
  }

  // Holder of the hit of a query: the hit never escapes anyFrontFaceHit, and
  // only the face index of it is read (a worker thread has its own)
  private static readonly hitStore = new RpkRayHit();
}
