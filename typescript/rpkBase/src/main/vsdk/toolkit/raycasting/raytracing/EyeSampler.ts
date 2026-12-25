import { Logger as VsdkLogger } from "@vitral/base/vsdk/toolkit/common/logging/Logger";
import { RayHitFlag } from "../../environment/geometry/elements/RayHitFlag";
import { RpkBackground } from "../../scene/RpkBackground";
import { CameraRaySampler } from "@vitral/base/vsdk/toolkit/environment/camera/CameraRaySampler";
import { SceneQuery } from "../../scene/SceneQuery";
import type { SceneQueryWorkspace } from "../../scene/SceneQuery";
import { PathRayType } from "@vitral/base/vsdk/toolkit/render/sampling/PathRayType";
import { SimpleRaytracingPathNode } from "../common/SimpleRaytracingPathNode";
import { Sampler } from "./Sampler";
import { ScatteringComponent } from "@vitral/base/vsdk/toolkit/environment/material/ScatteringComponent";

export class EyeSampler extends Sampler {
  public override sample(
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
    doRR = false,
    flags = ScatteringComponent.SCATTERING_ALL
  ): boolean {
    void sceneQuery;
    void sceneBackground;
    void x1;
    void x2;
    void doRR;
    void flags;

    if (prevNode !== null || thisNode !== null) {
      VsdkLogger.reportMessage(this, VsdkLogger.WARNING, "EyeSampler::sample", "Not first node in path ?!");
    }

    newNode.setDepth(0);
    newNode.setRayType(PathRayType.STOPS);

    const hit = newNode.hit;

    // Shading frame: X to the right of the image, Y downwards, Z the viewing direction
    const eyePosition = camera.getEyePosition();
    const right = camera.getLeft().multiply(-1.0);
    const down = camera.getUp().multiply(-1.0);
    hit.init(null, eyePosition, camera.getFront(), null);
    hit.setNormal(camera.getFront());
    const newFlags = hit.getFlags() | RayHitFlag.NORMAL | RayHitFlag.SHADING_FRAME;
    hit.setFlags(newFlags);
    hit.setShadingFrame(right, down, camera.getFront());

    newNode.setNormal(newNode.hit.getNormal());
    newNode.setGeometricFactor(1.0);

    newNode.setPdfFromPrev(1.0);

    newNode.setPdfFromNext(0.0);

    newNode.useBsdf = null;
    newNode.inBsdf = null;
    newNode.outBsdf = null;

    newNode.setAccUsedComponents(0);

    newNode.setAccumulatedRussianRouletteFactors(1.0);

    return true;
  }

  public override evalPDF(
    camera: CameraRaySampler,
    thisNode: SimpleRaytracingPathNode,
    newNode: SimpleRaytracingPathNode,
    epsilon: number,
    flags = ScatteringComponent.SCATTERING_ALL,
    probabilityDensityFunction: number[] | null = null,
    probabilityDensityFunctionRR: number[] | null = null
  ): number {
    void camera;
    void thisNode;
    void newNode;
    void flags;
    void probabilityDensityFunction;
    void probabilityDensityFunctionRR;
    return 1.0;
  }
}
