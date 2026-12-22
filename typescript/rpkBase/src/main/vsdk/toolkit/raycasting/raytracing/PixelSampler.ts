import { Numeric } from "../../environment/geometry/elements/Numeric";
import { Vector3Dd } from "@vitral/base/vsdk/toolkit/common/linealAlgebra/Vector3Dd";
import { RpkBackground } from "../../scene/RpkBackground";
import { CameraRaySampler } from "@vitral/base/vsdk/toolkit/environment/camera/CameraRaySampler";
import { SceneQuery } from "../../scene/SceneQuery";
import type { SceneQueryWorkspace } from "../../scene/SceneQuery";
import { PathRayType } from "../common/PathRayType";
import { SimpleRaytracingPathNode } from "../common/SimpleRaytracingPathNode";
import { Sampler } from "./Sampler";
import { ScatteringComponent } from "@vitral/base/vsdk/toolkit/environment/material/ScatteringComponent";

export class PixelSampler extends Sampler {
  private m_px: number; // Viewport position of the upper left corner of the pixel
  private m_py: number;

  public constructor() {
    super();
    this.m_px = 0.0;
    this.m_py = 0.0;
  }

  public override sample(
    camera: CameraRaySampler,
    sceneQuery: SceneQuery,
    sceneSceneQueryWorkspace: SceneQueryWorkspace,
    sceneBackground: RpkBackground | null,
    prevNode: SimpleRaytracingPathNode | null,
    thisNode: SimpleRaytracingPathNode,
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

    let dir = new Vector3Dd();

    dir = camera.generateDirection(this.m_px + x1, this.m_py + x2);
    const distPixel2 = dir.lengthSquared();
    const distPixel = globalThis.Math.sqrt(distPixel2);
    dir = dir.multiplyByInverse(distPixel, epsilon);

    const cosPixel = globalThis.Math.abs(camera.getFront().dotProduct(dir));

    const pixelArea = camera.getViewPlaneWidth() / camera.getViewportXSize()
      * (camera.getViewPlaneHeight() / camera.getViewportYSize());
    const pdfDir = (1.0 / pixelArea) * (distPixel2 / cosPixel); // 1 / Area pixel

    thisNode.m_rayType = PathRayType.STARTS;
    newNode.m_inBsdf = thisNode.m_outBsdf;

    if (!this.sampleTransfer(sceneQuery, sceneSceneQueryWorkspace, sceneBackground, thisNode, newNode, dir, pdfDir, epsilon)) {
      thisNode.m_rayType = PathRayType.STOPS;
      return false;
    }

    thisNode.m_bsdfEval.setMonochrome(1.0);

    thisNode.m_bsdfComp.Clear();
    thisNode.m_bsdfComp.Fill(thisNode.m_bsdfEval, ScatteringComponent.REFLECTION_DIFFUSE);

    thisNode.m_usedComponents = 0;
    newNode.m_accUsedComponents = thisNode.m_accUsedComponents | thisNode.m_usedComponents;

    newNode.accumulatedRussianRouletteFactors = thisNode.accumulatedRussianRouletteFactors;

    return true;
  }

  public SetPixel(defaultCamera: CameraRaySampler, nx: number, ny: number, camera: CameraRaySampler | null): void {
    void defaultCamera;
    void camera;

    this.m_px = nx;
    this.m_py = ny;
  }

  public override evalPDF(
    camera: CameraRaySampler,
    thisNode: SimpleRaytracingPathNode,
    newNode: SimpleRaytracingPathNode,
    epsilon: number,
    flags = ScatteringComponent.SCATTERING_ALL,
    pdf: number[] | null = null,
    pdfRR: number[] | null = null
  ): number {
    void flags;

    let dist2: number;
    let dist: number;
    let cosA: number;
    let cosB: number;
    let localPdf: number;
    let outDir = new Vector3Dd();

    outDir = newNode.m_hit.getPoint().subtract(thisNode.m_hit.getPoint());
    dist2 = outDir.lengthSquared();
    dist = globalThis.Math.sqrt(dist2);
    outDir = outDir.multiplyByInverse(dist, epsilon);

    cosA = thisNode.m_normal.dotProduct(outDir);

    const pixelArea = camera.getViewPlaneWidth() / camera.getViewportXSize()
      * (camera.getViewPlaneHeight() / camera.getViewportYSize());
    localPdf = 1.0 / (pixelArea * cosA * cosA * cosA);

    cosB = -newNode.m_normal.dotProduct(outDir);
    localPdf = localPdf * cosB / dist2;

    if (pdf !== null && pdf.length > 0) {
      pdf[0] = localPdf;
    }
    if (pdfRR !== null && pdfRR.length > 0) {
      pdfRR[0] = 1.0;
    }

    return localPdf;
  }
}
