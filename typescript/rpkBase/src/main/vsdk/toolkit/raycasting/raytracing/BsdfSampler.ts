import { ColorRgbMutable } from "../../common/color/ColorRgbMutable";
import { Numeric } from "../../environment/geometry/elements/Numeric";
import { Vector3Dd } from "@vitral/base/vsdk/toolkit/common/linealAlgebra/Vector3Dd";
import { RpkBackground } from "../../scene/RpkBackground";
import { CameraRaySampler } from "@vitral/base/vsdk/toolkit/environment/camera/CameraRaySampler";
import { SceneQuery } from "../../scene/SceneQuery";
import type { SceneQueryWorkspace } from "../../scene/SceneQuery";
import { PathRayType } from "../common/PathRayType";
import { SimpleRaytracingPathNode } from "../common/SimpleRaytracingPathNode";
import { SurfaceSampler } from "./SurfaceSampler";
import { VSDK } from "@vitral/base/vsdk/toolkit/common/VSDK";
import { ScatteringComponent } from "@vitral/base/vsdk/toolkit/environment/material/ScatteringComponent";

export class BsdfSampler extends SurfaceSampler {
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
    void camera;
    const pdfDir = [0.0];

    let dir = new Vector3Dd(0.0, 0.0, 0.0);

    const shadingPointOk = [false];
    const thisShadingPoint = thisNode.m_hit.shadingPoint(shadingPointOk, epsilon);
    if (thisNode.m_useBsdf !== null && shadingPointOk[0]) {
      dir = thisNode.m_useBsdf.scatteringSample(
        thisShadingPoint,
        thisNode.m_inBsdf,
        thisNode.m_outBsdf,
        thisNode.m_inDirF,
        doRR,
        flags,
        x1,
        x2,
        pdfDir
      );
    }

    if (pdfDir[0]! <= epsilon) {
      return false;
    }

    newNode.accumulatedRussianRouletteFactors = thisNode.accumulatedRussianRouletteFactors;
    if (doRR) {
      let albedo = new ColorRgbMutable();
      albedo.clear();
      if (thisNode.m_useBsdf !== null && shadingPointOk[0]) {
        albedo = new ColorRgbMutable(thisNode.m_useBsdf.scatteredPower(flags, null));
      }
      newNode.accumulatedRussianRouletteFactors *= albedo.average();
    }

    SurfaceSampler.DetermineRayType(thisNode, newNode, dir);

    if (!this.sampleTransfer(sceneQuery, sceneSceneQueryWorkspace, sceneBackground, thisNode, newNode, dir, pdfDir[0]!, epsilon)) {
      thisNode.m_rayType = PathRayType.STOPS;
      return false;
    }

    thisNode.m_bsdfEval = this.DoBsdfEval(
      thisNode.m_useBsdf,
      thisNode.m_hit,
      thisNode.m_inBsdf,
      thisNode.m_outBsdf,
      thisNode.m_inDirF,
      newNode.m_inDirT,
      flags,
      thisNode.m_bsdfComp, epsilon
    );

    thisNode.m_usedComponents = flags;
    newNode.m_accUsedComponents = thisNode.m_accUsedComponents | thisNode.m_usedComponents;

    if (this.m_computeFromNextPdf && prevNode !== null) {
      const cosI = thisNode.m_normal.dotProduct(thisNode.m_inDirF);
      const pdfDirI = [0.0];
      const pdfRR = [0.0];

      if (thisNode.m_useBsdf !== null && shadingPointOk[0]) {
        thisNode.m_useBsdf.scatteringDensity(
          thisShadingPoint,
          thisNode.m_outBsdf,
          thisNode.m_inBsdf,
          newNode.m_inDirT,
          thisNode.m_inDirF,
          flags,
          pdfDirI,
          pdfRR
        );
      }

      prevNode.m_rrPdfFromNext = pdfRR[0]!;
      prevNode.m_pdfFromNext = pdfDirI[0]! * thisNode.m_G / cosI;
    }

    return true;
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
    void camera;
    const pdfH = [0.0];
    const pdfRRH = [0.0];

    const outPdf = pdf ?? pdfH;
    const outPdfRR = pdfRR ?? pdfRRH;

    let outDir = new Vector3Dd();

    outDir = newNode.m_hit.getPoint().subtract(thisNode.m_hit.getPoint());
    const dist2 = outDir.lengthSquared();
    const dist = globalThis.Math.sqrt(dist2);
    outDir = outDir.multiplyByInverse(dist, epsilon);

    const pdfDir = [0.0];
    outPdfRR[0] = 0.0;
    const shadingPointOk = [false];
    const thisShadingPoint = thisNode.m_hit.shadingPoint(shadingPointOk, epsilon);
    if (thisNode.m_useBsdf !== null && shadingPointOk[0]) {
      thisNode.m_useBsdf.scatteringDensity(
        thisShadingPoint,
        thisNode.m_inBsdf,
        thisNode.m_outBsdf,
        thisNode.m_inDirF,
        outDir,
        flags,
        pdfDir,
        outPdfRR
      );
    }

    const cosA = -outDir.dotProduct(newNode.m_normal);

    outPdf[0] = pdfDir[0]! * cosA / dist2;

    return outPdf[0] * outPdfRR[0];
  }

  public override EvalPDFPrev(
    prevNode: SimpleRaytracingPathNode,
    thisNode: SimpleRaytracingPathNode,
    newNode: SimpleRaytracingPathNode,
    flags: number,
    pdf: number[] | null,
    pdfRR: number[] | null,
    epsilon: number
  ): number {
    void newNode;
    const pdfH = [0.0];
    const pdfRRH = [0.0];
    let outDir = new Vector3Dd();

    const outPdf = pdf ?? pdfH;
    const outPdfRR = pdfRR ?? pdfRRH;

    outDir = prevNode.m_hit.getPoint().subtract(thisNode.m_hit.getPoint());
    outDir = outDir.normalized(epsilon);

    const pdfDir = [0.0];
    outPdfRR[0] = 0.0;
    const shadingPointOk = [false];
    const thisShadingPoint = thisNode.m_hit.shadingPoint(shadingPointOk, epsilon);
    if (thisNode.m_useBsdf !== null && shadingPointOk[0]) {
      thisNode.m_useBsdf.scatteringDensity(
        thisShadingPoint,
        thisNode.m_outBsdf,
        thisNode.m_inBsdf,
        outDir,
        thisNode.m_inDirF,
        flags,
        pdfDir,
        outPdfRR
      );
    }

    const cosB = thisNode.m_inDirF.dotProduct(thisNode.m_normal);

    outPdf[0] = pdfDir[0]! * thisNode.m_G / cosB;

    return outPdf[0] * outPdfRR[0];
  }
}
