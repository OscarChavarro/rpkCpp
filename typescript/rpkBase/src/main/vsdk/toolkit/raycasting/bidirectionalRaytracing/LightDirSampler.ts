import { Logger as VsdkLogger } from "@vitral/base/vsdk/toolkit/common/logging/Logger";
import { Numeric } from "../../environment/geometry/elements/Numeric";
import { Vector3Dd } from "@vitral/base/vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd";
import type { ColorRgb } from "@vitral/base/vsdk/toolkit/common/color/ColorRgb";
import { RpkBackground } from "../../scene/RpkBackground";
import { CameraRaySampler } from "@vitral/base/vsdk/toolkit/environment/camera/CameraRaySampler";
import { SceneQuery } from "../../scene/SceneQuery";
import type { SceneQueryWorkspace } from "../../scene/SceneQuery";
import { PathRayType } from "@vitral/base/vsdk/toolkit/render/sampling/PathRayType";
import { SimpleRaytracingPathNode } from "../common/SimpleRaytracingPathNode";
import { Sampler } from "../raytracing/Sampler";
import { VSDK } from "@vitral/base/vsdk/toolkit/common/VSDK";
import { ScatteringComponent } from "@vitral/base/vsdk/toolkit/environment/material/ScatteringComponent";
import { PathVertex } from "@vitral/base/vsdk/toolkit/render/sampling/PathVertex";

export class LightDirSampler extends Sampler {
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
    void camera;
    void prevNode;
    void doRR;
    const pdfDir = [0.0];

    if (thisNode === null || thisNode.hit.getMaterial() === null || !thisNode.hit.getMaterial()!.hasEmission()) {
      VsdkLogger.reportMessage(this, VsdkLogger.ERROR, "CLightDirSampler::sample", "No EDF");
      return false;
    }

    let dir = new Vector3Dd(0.0, 0.0, 0.0);
    const lightContextOk = [false];
    const lightContext = thisNode.hit.shadingPoint(lightContextOk, epsilon);
    if (!lightContextOk[0]) {
      return false;
    }
    const emittedRadiance: ColorRgb[] = [];
    dir = thisNode.hit.getMaterial()!.emissionSample(lightContext, ScatteringComponent.DIFFUSE, x1, x2, emittedRadiance, pdfDir);
    thisNode.getBsdfEval().set(emittedRadiance[0]!.getR(), emittedRadiance[0]!.getG(), emittedRadiance[0]!.getB());

    if (pdfDir[0]! < epsilon) {
      return false;
    }

    thisNode.setRayType(PathRayType.STARTS);
    newNode.inBsdf = thisNode.outBsdf;

    if (!this.sampleTransfer(sceneQuery, sceneSceneQueryWorkspace, sceneBackground, thisNode, newNode, dir, pdfDir[0]!, epsilon)) {
      thisNode.setRayType(PathRayType.STOPS);
      return false;
    }

    thisNode.bsdfComp.Clear();
    thisNode.bsdfComp.Fill(thisNode.getBsdfEval(), ScatteringComponent.REFLECTION_DIFFUSE);

    thisNode.setUsedComponents(0);
    newNode.setAccUsedComponents(thisNode.getAccUsedComponents() | thisNode.getUsedComponents());

    newNode.setAccumulatedRussianRouletteFactors(thisNode.getAccumulatedRussianRouletteFactors());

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
    void flags;
    let pdfDir: number;

    if (thisNode.hit.getMaterial() === null || !thisNode.hit.getMaterial()!.hasEmission()) {
      VsdkLogger.reportMessage(this, VsdkLogger.ERROR, "CLightDirSampler::evalPdf", "No EDF");
      return 0.0;
    }

    let outDir = new Vector3Dd();

    outDir = newNode.hit.getPoint().subtract(thisNode.hit.getPoint());
    const dist2 = outDir.lengthSquared();
    const dist = globalThis.Math.sqrt(dist2);
    outDir = outDir.multiplyByInverse(dist, epsilon);

    const shadingPointOk = [false];
    const lightShadingPoint = thisNode.hit.shadingPoint(shadingPointOk, epsilon);
    if (!shadingPointOk[0]) {
      return 0.0;
    }
    const outPdf = [0.0];
    thisNode.hit.getMaterial()!.emissionEvaluate(lightShadingPoint, outDir, ScatteringComponent.DIFFUSE, outPdf);
    pdfDir = outPdf[0]!;

    if (pdfDir < 0.0) {
      return 0.0;
    }

    const cosA = -outDir.dotProduct(newNode.getNormal());

    const pdf = PathVertex.areaDensity(pdfDir, cosA, dist2);
    if (probabilityDensityFunction !== null && probabilityDensityFunction.length > 0) {
      probabilityDensityFunction[0] = pdf;
    }
    if (probabilityDensityFunctionRR !== null && probabilityDensityFunctionRR.length > 0) {
      probabilityDensityFunctionRR[0] = 1.0;
    }

    return pdf;
  }
}
