import { ColorRgbMutable } from "@vitral/base/vsdk/toolkit/common/color/ColorRgbMutable";
import { Numeric } from "../../environment/geometry/elements/Numeric";
import { Vector3Dd } from "@vitral/base/vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd";
import { RpkBackground } from "../../scene/RpkBackground";
import { CameraRaySampler } from "@vitral/base/vsdk/toolkit/environment/camera/CameraRaySampler";
import { SceneQuery } from "../../scene/SceneQuery";
import type { SceneQueryWorkspace } from "../../scene/SceneQuery";
import { PathRayType } from "@vitral/base/vsdk/toolkit/render/sampling/PathRayType";
import { SimpleRaytracingPathNode } from "../common/SimpleRaytracingPathNode";
import { SurfaceSampler } from "./SurfaceSampler";
import { VSDK } from "@vitral/base/vsdk/toolkit/common/VSDK";
import { ScatteringComponent } from "@vitral/base/vsdk/toolkit/environment/material/ScatteringComponent";
import { PathVertex } from "@vitral/base/vsdk/toolkit/render/sampling/PathVertex";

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
    const thisShadingPoint = thisNode.hit.shadingPoint(shadingPointOk, epsilon);
    if (thisNode.useBsdf !== null && shadingPointOk[0]) {
      dir = thisNode.useBsdf.scatteringSample(
        thisShadingPoint,
        thisNode.inBsdf,
        thisNode.outBsdf,
        thisNode.getInDirF(),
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

    newNode.setAccumulatedRussianRouletteFactors(thisNode.getAccumulatedRussianRouletteFactors());
    if (doRR) {
      let albedo = new ColorRgbMutable();
      albedo.clear();
      if (thisNode.useBsdf !== null && shadingPointOk[0]) {
        albedo = new ColorRgbMutable(thisNode.useBsdf.scatteredPower(flags, null));
      }
      newNode.setAccumulatedRussianRouletteFactors(newNode.getAccumulatedRussianRouletteFactors() * albedo.average());
    }

    SurfaceSampler.DetermineRayType(thisNode, newNode, dir);

    if (!this.sampleTransfer(sceneQuery, sceneSceneQueryWorkspace, sceneBackground, thisNode, newNode, dir, pdfDir[0]!, epsilon)) {
      thisNode.setRayType(PathRayType.STOPS);
      return false;
    }

    thisNode.setBsdfEval(this.DoBsdfEval(
      thisNode.useBsdf,
      thisNode.hit,
      thisNode.inBsdf,
      thisNode.outBsdf,
      thisNode.getInDirF(),
      newNode.getInDirT(),
      flags,
      thisNode.bsdfComp, epsilon
    ));

    thisNode.setUsedComponents(flags);
    newNode.setAccUsedComponents(thisNode.getAccUsedComponents() | thisNode.getUsedComponents());

    if (this.computeFromNextPdf && prevNode !== null) {
      const cosI = thisNode.getNormal().dotProduct(thisNode.getInDirF());
      const pdfDirI = [0.0];
      const pdfRR = [0.0];

      if (thisNode.useBsdf !== null && shadingPointOk[0]) {
        thisNode.useBsdf.scatteringDensity(
          thisShadingPoint,
          thisNode.outBsdf,
          thisNode.inBsdf,
          newNode.getInDirT(),
          thisNode.getInDirF(),
          flags,
          pdfDirI,
          pdfRR
        );
      }

      prevNode.setRrPdfFromNext(pdfRR[0]!);
      prevNode.setPdfFromNext(thisNode.previousAreaDensity(pdfDirI[0]!, cosI));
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

    outDir = newNode.hit.getPoint().subtract(thisNode.hit.getPoint());
    const dist2 = outDir.lengthSquared();
    const dist = globalThis.Math.sqrt(dist2);
    outDir = outDir.multiplyByInverse(dist, epsilon);

    const pdfDir = [0.0];
    outPdfRR[0] = 0.0;
    const shadingPointOk = [false];
    const thisShadingPoint = thisNode.hit.shadingPoint(shadingPointOk, epsilon);
    if (thisNode.useBsdf !== null && shadingPointOk[0]) {
      thisNode.useBsdf.scatteringDensity(
        thisShadingPoint,
        thisNode.inBsdf,
        thisNode.outBsdf,
        thisNode.getInDirF(),
        outDir,
        flags,
        pdfDir,
        outPdfRR
      );
    }

    const cosA = -outDir.dotProduct(newNode.getNormal());

    outPdf[0] = PathVertex.areaDensity(pdfDir[0]!, cosA, dist2);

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

    outDir = prevNode.hit.getPoint().subtract(thisNode.hit.getPoint());
    outDir = outDir.normalized(epsilon);

    const pdfDir = [0.0];
    outPdfRR[0] = 0.0;
    const shadingPointOk = [false];
    const thisShadingPoint = thisNode.hit.shadingPoint(shadingPointOk, epsilon);
    if (thisNode.useBsdf !== null && shadingPointOk[0]) {
      thisNode.useBsdf.scatteringDensity(
        thisShadingPoint,
        thisNode.outBsdf,
        thisNode.inBsdf,
        outDir,
        thisNode.getInDirF(),
        flags,
        pdfDir,
        outPdfRR
      );
    }

    const cosB = thisNode.getInDirF().dotProduct(thisNode.getNormal());

    outPdf[0] = thisNode.previousAreaDensity(pdfDir[0]!, cosB);

    return outPdf[0] * outPdfRR[0];
  }
}
