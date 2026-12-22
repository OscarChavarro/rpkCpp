import { CoordinateSystem } from "@vitral/base/vsdk/toolkit/common/linealAlgebra/CoordinateSystem";
import { RayExclusionSet } from "../../environment/geometry/elements/RayExclusionSet";
import { Numeric } from "../../environment/geometry/elements/Numeric";
import { Ray } from "@vitral/base/vsdk/toolkit/environment/geometry/element/Ray";
import { Vector3Dd } from "@vitral/base/vsdk/toolkit/common/linealAlgebra/Vector3Dd";
import type { PhongMaterial } from "@vitral/base/vsdk/toolkit/environment/material/PhongMaterial";
import { RayHitFlag } from "../../environment/geometry/elements/RayHitFlag";
import { CameraRaySampler } from "@vitral/base/vsdk/toolkit/environment/camera/CameraRaySampler";
import { SceneQuery } from "../../scene/SceneQuery";
import type { SceneQueryWorkspace } from "../../scene/SceneQuery";
import { Patch } from "../../environment/geometry/elements/Patch";
import { RpkRayHit } from "../../environment/geometry/elements/RpkRayHit";
import { SimpleRaytracingPathNode } from "./SimpleRaytracingPathNode";
import { VSDK } from "@vitral/base/vsdk/toolkit/common/VSDK";
import { Double } from "@vitral/base/java/lang/Double";

export class RayTools {
  private static countRay(workspace: SceneQueryWorkspace): void {
    const statistics = workspace.getRayStatistics();
    if (statistics !== null) {
      statistics.recordRay();
    }
  }

  private static pathFrontHitFlags(): number {
    return RayHitFlag.FRONT | RayHitFlag.POINT | RayHitFlag.MATERIAL;
  }

  private static traceWorld(
    sceneQuery: SceneQuery,
    sceneWorldSceneQueryWorkspace: SceneQueryWorkspace,
    ray: Ray,
    patch: Patch | null,
    flags: number,
    extraPatch: Patch | null,
    hitStore: RpkRayHit | null,
    epsilon: number
  ): RpkRayHit | null {
    const myHitStore = new RpkRayHit();
    const dist = [Double.MAX_VALUE];
    const localHitStore = hitStore === null ? myHitStore : hitStore;

    const exclusions = new RayExclusionSet(patch, patch !== null ? patch.twin : null, extraPatch);
    const result = sceneQuery.intersect(ray, 0.0, dist, flags, localHitStore, exclusions, sceneWorldSceneQueryWorkspace);

    if (result !== null) {
      const frame = result.getShadingFrame();
      result.setShadingFrame(frame, epsilon);
    }

    return result;
  }

  public static findRayIntersection(
    sceneQuery: SceneQuery,
    sceneWorldSceneQueryWorkspace: SceneQueryWorkspace,
    ray: Ray,
    patch: Patch | null,
    currentBsdf: PhongMaterial | null,
    hitStore: RpkRayHit | null,
    epsilon: number
  ): RpkRayHit | null {
    let hitFlags: number;

    if (currentBsdf === null) {
      hitFlags = RayTools.pathFrontHitFlags();
    }
    else {
      hitFlags = RayTools.pathFrontHitFlags() | RayHitFlag.BACK;
    }

    let newHit = RayTools.traceWorld(sceneQuery, sceneWorldSceneQueryWorkspace, ray, patch, hitFlags, null, hitStore, epsilon);
    RayTools.countRay(sceneWorldSceneQueryWorkspace);

    if (newHit !== null
      && (newHit.getFlags() & RayHitFlag.BACK) !== 0
      && newHit.getPatch() !== null
      && newHit.getPatch()!.material !== currentBsdf) {
      newHit = RayTools.traceWorld(sceneQuery, sceneWorldSceneQueryWorkspace, ray, patch, hitFlags, newHit.getPatch(), hitStore, epsilon);
      RayTools.countRay(sceneWorldSceneQueryWorkspace);
    }

    return newHit;
  }

  public static pathNodesVisible(
    sceneQuery: SceneQuery,
    sceneWorldSceneQueryWorkspace: SceneQueryWorkspace,
    node1: SimpleRaytracingPathNode,
    node2: SimpleRaytracingPathNode,
    epsilon: number
  ): boolean {
    const patch1 = node1.m_hit.getPatch();
    const patch2 = node2.m_hit.getPatch();
    if (patch1 !== null && patch1 === patch2) {
      return false;
    }

    let dir = new Vector3Dd();
    let ray = new Ray();
    const hitStore = new RpkRayHit();
    const fDistance = [0.0];

    dir = node2.m_hit.getPoint().subtract(node1.m_hit.getPoint());

    const dist2 = dir.lengthSquared();
    let dist = globalThis.Math.sqrt(dist2);
    dir = dir.multiplyByInverse(dist, epsilon);

    dist = dist * (1.0 - epsilon);

    ray = ray.withOrigin(node1.m_hit.getPoint());
    ray = ray.withDirection(dir);

    const cosRay1 = dir.dotProduct(node1.m_normal);
    const cosRay2 = -dir.dotProduct(node2.m_normal);

    let doTest = false;

    if (cosRay1 > 0.0) {
      if (cosRay2 > 0.0) {
        doTest = true;
      }
      else if (node1.m_inBsdf === node2.m_outBsdf) {
        doTest = true;
      }
    }
    else if (cosRay2 > 0.0) {
      if (node1.m_outBsdf === node2.m_inBsdf) {
        doTest = true;
      }
    }
    else if (node1.m_outBsdf === node2.m_outBsdf) {
      doTest = true;
    }

    let visible: boolean;
    if (doTest) {
      if (patch2 !== null && patch2.hasZeroVertices()) {
        fDistance[0] = Double.MAX_VALUE;
      }
      else {
        fDistance[0] = dist;
      }

      const exclusions = new RayExclusionSet(
        patch2,
        patch1,
        patch1 !== null ? patch1.twin : null
      );
      const hit = sceneQuery.intersect(
        ray,
        0.0,
        fDistance,
        RayHitFlag.FRONT | RayHitFlag.BACK | RayHitFlag.ANY,
        hitStore,
        exclusions,
        sceneWorldSceneQueryWorkspace
      );
      visible = hit === null;

      RayTools.countRay(sceneWorldSceneQueryWorkspace);
    }
    else {
      visible = false;
    }

    return visible;
  }

  public static eyeNodeVisible(
    camera: CameraRaySampler,
    sceneQuery: SceneQuery,
    sceneWorldSceneQueryWorkspace: SceneQueryWorkspace,
    eyeNode: SimpleRaytracingPathNode,
    node: SimpleRaytracingPathNode,
    pixX: number[] | null,
    pixY: number[] | null,
    epsilon: number
  ): boolean {
    let dir = new Vector3Dd();
    let ray = new Ray();
    const hitStore = new RpkRayHit();
    const fDistance = [0.0];

    dir = node.m_hit.getPoint().subtract(eyeNode.m_hit.getPoint());

    const dist2 = dir.lengthSquared();
    let dist = globalThis.Math.sqrt(dist2);

    dir = dir.multiplyByInverse(dist, epsilon);

    // Screen coordinates at distance 1 from the eye: x to the right (-left), y downwards (-up)
    const z = dir.dotProduct(camera.getFront());

    let visible = false;
    if (z > 0.0) {
      const x = -dir.dotProduct(camera.getLeft());
      const xz = x / z;

      if (globalThis.Math.abs(xz) < camera.getViewPlaneWidth() / 2.0) {
        const y = -dir.dotProduct(camera.getUp());
        const yz = y / z;

        if (globalThis.Math.abs(yz) < camera.getViewPlaneHeight() / 2.0) {
          dist = dist * (1.0 - epsilon);

          ray = ray.withOrigin(eyeNode.m_hit.getPoint());
          ray = ray.withDirection(dir);

          const cosRayEye = dir.dotProduct(eyeNode.m_normal);
          const cosRayLight = -dir.dotProduct(node.m_normal);

          if (cosRayLight > 0.0 && cosRayEye > 0.0) {
            fDistance[0] = dist;
            const nodePatch = node.m_hit.getPatch();
            const eyePatch = eyeNode.m_hit.getPatch();
            const exclusions = new RayExclusionSet(
              nodePatch,
              eyePatch,
              eyePatch !== null ? eyePatch.twin : null
            );
            const hit = sceneQuery.intersect(
              ray,
              0.0,
              fDistance,
              RayHitFlag.FRONT | RayHitFlag.ANY,
              hitStore,
              exclusions,
              sceneWorldSceneQueryWorkspace
            );
            visible = hit === null;

            if (visible) {
              if (pixX !== null && pixX.length > 0) {
                pixX[0] = xz;
              }
              if (pixY !== null && pixY.length > 0) {
                pixY[0] = yz;
              }
            }
          }
        }
      }
    }

    return visible;
  }
}
