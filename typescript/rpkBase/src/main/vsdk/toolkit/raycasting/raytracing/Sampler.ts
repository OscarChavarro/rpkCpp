import { Ray } from "@vitral/base/vsdk/toolkit/environment/geometry/element/Ray";
import { Vector3Dd } from "@vitral/base/vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd";
import { RayHitFlag } from "../../environment/geometry/elements/RayHitFlag";
import { RpkBackground } from "../../scene/RpkBackground";
import { CameraRaySampler } from "@vitral/base/vsdk/toolkit/environment/camera/CameraRaySampler";
import { SceneQuery } from "../../scene/SceneQuery";
import type { SceneQueryWorkspace } from "../../scene/SceneQuery";
import { PathRayType } from "@vitral/base/vsdk/toolkit/render/sampling/PathRayType";
import { RayTools } from "../common/RayTools";
import { SimpleRaytracingPathNode } from "../common/SimpleRaytracingPathNode";
import { VSDK } from "@vitral/base/vsdk/toolkit/common/VSDK";

export abstract class Sampler {

  protected sampleTransfer(
    sceneQuery: SceneQuery,
    sceneSceneQueryWorkspace: SceneQueryWorkspace,
    sceneBackground: RpkBackground | null,
    thisNode: SimpleRaytracingPathNode,
    newNode: SimpleRaytracingPathNode,
    dir: Vector3Dd,
    pdfDir: number,
    epsilon: number
  ): boolean {
    let ray = new Ray();
    ray = ray.withOrigin(thisNode.hit.getPoint());
    ray = ray.withDirection(dir);

    newNode.setDepth(thisNode.getDepth() + 1);
    newNode.setRayType(PathRayType.STOPS);
    const hit = RayTools.findRayIntersection(
      sceneQuery,
      sceneSceneQueryWorkspace,
      ray,
      thisNode.hit.getPatch(),
      newNode.inBsdf,
      newNode.hit, epsilon
    );

    if (hit === null) {
      if (sceneBackground !== null) {
        newNode.hit.init(sceneBackground.bkgPatch, null, dir, null);
        newNode.setInDirT(dir);
        newNode.setInDirF(new Vector3Dd(dir.x(), dir.y(), dir.z()));
        newNode.setPdfFromPrev(pdfDir);
        newNode.setGeometricFactor(globalThis.Math.abs(thisNode.hit.getNormal().dotProduct(newNode.getInDirT())));
        newNode.inBsdf = thisNode.outBsdf;
        newNode.useBsdf = null;
        newNode.outBsdf = null;
        newNode.setRayType(PathRayType.ENVIRONMENT);
        const newFlags = newNode.hit.getFlags() | RayHitFlag.FRONT;
        newNode.hit.setFlags(newFlags);

        return true;
      }
      return false;
    }

    if ((hit.getFlags() & RayHitFlag.BACK) !== 0) {
      let normal = new Vector3Dd();
      normal = newNode.hit.getNormal().multiply(-1.0);
      newNode.hit.setNormal(normal);
    }

    newNode.setInDirT(ray.getDirection());
    newNode.setInDirF(newNode.getInDirT().multiply(-1.0));

    if (newNode.hit.getNormal().dotProduct(newNode.getInDirF()) < 0.0) {
      return false;
    }

    let tmpVec = new Vector3Dd();

    const cosA = globalThis.Math.abs(thisNode.hit.getNormal().dotProduct(newNode.getInDirT()));
    const cosB = globalThis.Math.abs(newNode.hit.getNormal().dotProduct(newNode.getInDirT()));
    tmpVec = newNode.hit.getPoint().subtract(thisNode.hit.getPoint());
    const dist2 = tmpVec.lengthSquared();

    if (dist2 < epsilon) {
      return false;
    }

    newNode.arrive(pdfDir, cosA, cosB, dist2); // Integrate over area !

    return true;
  }

  public abstract sample(
    camera: CameraRaySampler,
    sceneQuery: SceneQuery,
    sceneSceneQueryWorkspace: SceneQueryWorkspace,
    sceneBackground: RpkBackground | null,
    prevNode: SimpleRaytracingPathNode | null,
    thisNode: SimpleRaytracingPathNode | null,
    newNode: SimpleRaytracingPathNode,
    x1: number,
    x2: number,
    epsilon: number,
    doRR?: boolean,
    flags?: number
  ): boolean;

  public abstract evalPDF(
    camera: CameraRaySampler,
    thisNode: SimpleRaytracingPathNode,
    newNode: SimpleRaytracingPathNode,
    epsilon: number,
    flags?: number,
    probabilityDensityFunction?: number[] | null,
    probabilityDensityFunctionRR?: number[] | null
  ): number;
}
