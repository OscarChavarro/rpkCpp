import { Logger as VsdkLogger } from "@vitral/base/vsdk/toolkit/common/logging/Logger";
import { Numeric } from "../../environment/geometry/elements/Numeric";
import { Vector3Dd } from "@vitral/base/vsdk/toolkit/common/linealAlgebra/Vector3Dd";
import type { ColorRgb } from "@vitral/base/vsdk/toolkit/common/color/ColorRgb";
import { RpkBackground } from "../../scene/RpkBackground";
import { CameraRaySampler } from "@vitral/base/vsdk/toolkit/environment/camera/CameraRaySampler";
import { SceneQuery } from "../../scene/SceneQuery";
import type { SceneQueryWorkspace } from "../../scene/SceneQuery";
import { PathRayType } from "../common/PathRayType";
import { SimpleRaytracingPathNode } from "../common/SimpleRaytracingPathNode";
import { Sampler } from "../raytracing/Sampler";
import { VSDK } from "@vitral/base/vsdk/toolkit/common/VSDK";
import { ScatteringComponent } from "@vitral/base/vsdk/toolkit/environment/material/ScatteringComponent";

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

    if (thisNode === null || thisNode.m_hit.getMaterial() === null || !thisNode.m_hit.getMaterial()!.hasEmission()) {
      VsdkLogger.reportMessage(this, VsdkLogger.ERROR, "CLightDirSampler::sample", "No EDF");
      return false;
    }

    let dir = new Vector3Dd(0.0, 0.0, 0.0);
    const lightContextOk = [false];
    const lightContext = thisNode.m_hit.shadingPoint(lightContextOk, epsilon);
    if (!lightContextOk[0]) {
      return false;
    }
    const emittedRadiance: ColorRgb[] = [];
    dir = thisNode.m_hit.getMaterial()!.emissionSample(lightContext, ScatteringComponent.DIFFUSE, x1, x2, emittedRadiance, pdfDir);
    thisNode.m_bsdfEval.set(emittedRadiance[0]!.getR(), emittedRadiance[0]!.getG(), emittedRadiance[0]!.getB());

    if (pdfDir[0]! < epsilon) {
      return false;
    }

    thisNode.m_rayType = PathRayType.STARTS;
    newNode.m_inBsdf = thisNode.m_outBsdf;

    if (!this.sampleTransfer(sceneQuery, sceneSceneQueryWorkspace, sceneBackground, thisNode, newNode, dir, pdfDir[0]!, epsilon)) {
      thisNode.m_rayType = PathRayType.STOPS;
      return false;
    }

    thisNode.m_bsdfComp.Clear();
    thisNode.m_bsdfComp.Fill(thisNode.m_bsdfEval, ScatteringComponent.REFLECTION_DIFFUSE);

    thisNode.m_usedComponents = 0;
    newNode.m_accUsedComponents = thisNode.m_accUsedComponents | thisNode.m_usedComponents;

    newNode.accumulatedRussianRouletteFactors = thisNode.accumulatedRussianRouletteFactors;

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

    if (thisNode.m_hit.getMaterial() === null || !thisNode.m_hit.getMaterial()!.hasEmission()) {
      VsdkLogger.reportMessage(this, VsdkLogger.ERROR, "CLightDirSampler::evalPdf", "No EDF");
      return 0.0;
    }

    let outDir = new Vector3Dd();

    outDir = newNode.m_hit.getPoint().subtract(thisNode.m_hit.getPoint());
    const dist2 = outDir.lengthSquared();
    const dist = globalThis.Math.sqrt(dist2);
    outDir = outDir.multiplyByInverse(dist, epsilon);

    const shadingPointOk = [false];
    const lightShadingPoint = thisNode.m_hit.shadingPoint(shadingPointOk, epsilon);
    if (!shadingPointOk[0]) {
      return 0.0;
    }
    const outPdf = [0.0];
    thisNode.m_hit.getMaterial()!.emissionEvaluate(lightShadingPoint, outDir, ScatteringComponent.DIFFUSE, outPdf);
    pdfDir = outPdf[0]!;

    if (pdfDir < 0.0) {
      return 0.0;
    }

    const cosA = -outDir.dotProduct(newNode.m_normal);

    const pdf = pdfDir * cosA / dist2;
    if (probabilityDensityFunction !== null && probabilityDensityFunction.length > 0) {
      probabilityDensityFunction[0] = pdf;
    }
    if (probabilityDensityFunctionRR !== null && probabilityDensityFunctionRR.length > 0) {
      probabilityDensityFunctionRR[0] = 1.0;
    }

    return pdf;
  }
}
