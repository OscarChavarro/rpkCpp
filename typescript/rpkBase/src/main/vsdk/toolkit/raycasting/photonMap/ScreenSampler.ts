/**
Samples a random point on the view screen and traces the viewing ray.
*/

import { Numeric } from "../../environment/geometry/elements/Numeric";
import { Vector3Dd } from "@vitral/base/vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd";
import { RpkBackground } from "../../scene/RpkBackground";
import { CameraRaySampler } from "@vitral/base/vsdk/toolkit/environment/camera/CameraRaySampler";
import { SceneQuery } from "../../scene/SceneQuery";
import type { SceneQueryWorkspace } from "../../scene/SceneQuery";
import { PathRayType } from "@vitral/base/vsdk/toolkit/render/sampling/PathRayType";
import { SimpleRaytracingPathNode } from "../common/SimpleRaytracingPathNode";
import { Sampler } from "../raytracing/Sampler";
import { ScatteringComponent } from "@vitral/base/vsdk/toolkit/environment/material/ScatteringComponent";
import { PathVertex } from "@vitral/base/vsdk/toolkit/render/sampling/PathVertex";

export class ScreenSampler extends Sampler {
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
    void prevNode;
    void doRR;
    void flags;

    if (thisNode === null) {
      return false;
    }

    let dir = new Vector3Dd();

    dir = camera.generateDirection(camera.getViewportXSize() * x1, camera.getViewportYSize() * x2);
    const distScreen2 = dir.lengthSquared();
    const distScreen = globalThis.Math.sqrt(distScreen2);
    dir = dir.multiplyByInverse(distScreen, epsilon);

    const cosScreen = globalThis.Math.abs(camera.getFront().dotProduct(dir));

    const pdfDir =
      (1.0 / (camera.getViewPlaneWidth() * camera.getViewPlaneHeight())) // 1 / Area screen
      * (distScreen2 / cosScreen);

    thisNode.setRayType(PathRayType.STARTS);
    newNode.inBsdf = thisNode.outBsdf;

    if (!this.sampleTransfer(sceneQuery, sceneSceneQueryWorkspace, sceneBackground, thisNode, newNode, dir, pdfDir, epsilon)) {
      thisNode.setRayType(PathRayType.STOPS);
      return false;
    }

    thisNode.getBsdfEval().setMonochrome(1.0);
    thisNode.bsdfComp.Clear();
    thisNode.bsdfComp.Fill(thisNode.getBsdfEval(), ScatteringComponent.REFLECTION_DIFFUSE);

    thisNode.setUsedComponents(0);
    newNode.setAccUsedComponents(thisNode.getAccUsedComponents() | thisNode.getUsedComponents());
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
    void flags;

    let outDir = new Vector3Dd();

    outDir = newNode.hit.getPoint().subtract(thisNode.hit.getPoint());
    const dist2 = outDir.lengthSquared();
    const dist = globalThis.Math.sqrt(dist2);
    outDir = outDir.multiplyByInverse(dist, epsilon);

    const cosA = thisNode.getNormal().dotProduct(outDir);
    let pdf = 1.0 /
      (camera.getViewPlaneHeight() * camera.getViewPlaneWidth() * cosA * cosA * cosA);

    const cosB = -newNode.getNormal().dotProduct(outDir);
    pdf = PathVertex.areaDensity(pdf, cosB, dist2);

    if (probabilityDensityFunction !== null && probabilityDensityFunction.length > 0) {
      probabilityDensityFunction[0] = pdf;
    }
    if (probabilityDensityFunctionRR !== null && probabilityDensityFunctionRR.length > 0) {
      probabilityDensityFunctionRR[0] = 1.0;
    }

    return pdf;
  }
}

