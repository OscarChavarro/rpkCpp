import { Logger as VsdkLogger } from "@vitral/base/vsdk/toolkit/common/logging/Logger";
import { Vector3Dd } from "@vitral/base/vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd";
import { RpkBackground } from "../../scene/RpkBackground";
import { CameraRaySampler } from "@vitral/base/vsdk/toolkit/environment/camera/CameraRaySampler";
import { SceneQuery } from "../../scene/SceneQuery";
import type { SceneQueryWorkspace } from "../../scene/SceneQuery";
import { Patch } from "../../environment/geometry/elements/Patch";
import { PathRayType } from "@vitral/base/vsdk/toolkit/render/sampling/PathRayType";
import { SimpleRaytracingPathNode } from "../common/SimpleRaytracingPathNode";
import { NextEventSampler } from "../raytracing/NextEventSampler";
import { LightList } from "./LightList";
import { LightListIterator } from "./LightListIterator";
import { VSDK } from "@vitral/base/vsdk/toolkit/common/VSDK";
import { ScatteringComponent } from "@vitral/base/vsdk/toolkit/environment/material/ScatteringComponent";

export class UniformLightSampler extends NextEventSampler {
  private lightList: LightList | null;
  private iterator: LightListIterator | null;
  private currentPatch: Patch | null;
  private unitsActive: boolean;

  public constructor(inLightList: LightList | null) {
    super();
    this.lightList = inLightList;
    this.iterator = null;
    this.currentPatch = null;
    this.unitsActive = false;
  }

  public override ActivateFirstUnit(): boolean {
    if (this.lightList === null) {
      return false;
    }

    if (this.iterator === null) {
      this.iterator = new LightListIterator(this.lightList);
    }

    this.currentPatch = this.iterator.First(this.lightList);

    if (this.currentPatch !== null) {
      this.unitsActive = true;
      return true;
    }
    return false;
  }

  public override ActivateNextUnit(): boolean {
    this.currentPatch = this.iterator!.Next();
    return this.currentPatch !== null;
  }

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
    void sceneQuery;
    void sceneBackground;
    void prevNode;
    void doRR;

    let pdfLight: number;
    let pdfPoint: number;
    let light: Patch | null;
    let point = new Vector3Dd();

    newNode.setDepth(0);
    newNode.setRayType(PathRayType.STOPS);

    newNode.useBsdf = null;
    newNode.inBsdf = null;
    newNode.outBsdf = null;
    newNode.setGeometricFactor(1.0);

    if (this.unitsActive) {
      if (this.currentPatch !== null) {
        light = this.currentPatch;
        pdfLight = 1.0;
      }
      else {
        VsdkLogger.reportMessage(this, VsdkLogger.WARNING, "sample Unit Light Node", "No valid light selected");
        return false;
      }
    }
    else {
      if (this.lightList === null) {
        VsdkLogger.reportMessage(this, VsdkLogger.WARNING, "FillLightNode", "No light list available");
        return false;
      }
      const localX1 = [x1];
      const outPdfLight = [0.0];
      light = this.lightList.sample(localX1, outPdfLight);
      x1 = localX1[0]!;
      pdfLight = outPdfLight[0]!;

      if (light === null) {
        VsdkLogger.reportMessage(this, VsdkLogger.WARNING, "FillLightNode", "No light found");
        return false;
      }
    }

    if (light.hasZeroVertices()) {
      const pdf = [0.0];
      let dir = new Vector3Dd(0.0, 0.0, 0.0);

      if (light.material !== null && light.material.hasEmission() && thisNode !== null) {
        const thisContextOk = [false];
        const thisContext = thisNode.hit.shadingPoint(thisContextOk, epsilon);
        if (!thisContextOk[0]) {
          return false;
        }
        dir = light.material.emissionSample(thisContext, flags, x1, x2, null, pdf);
      }

      point = thisNode!.hit.getPoint().subtract(dir);

      newNode.hit.init(light, point, null, light.material);

      newNode.setInDirT(dir.multiply(-1.0));
      newNode.setInDirF(dir);
      newNode.setNormal(dir);

      pdfPoint = pdf[0]!;
    }
    else {
      point = light.uniformPoint(x1, x2)!;
      pdfPoint = 1.0 / light.getArea();

      newNode.hit.init(light, point, light.getNormal(), light.material);
      const normal = [new Vector3Dd()];
      newNode.hit.shadingNormal(normal, epsilon);
      newNode.hit.setNormal(normal[0]!);
      newNode.setNormal(newNode.hit.getNormal());
    }

    newNode.setPdfFromPrev(pdfLight * pdfPoint);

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
    pdf: number[] | null = null,
    pdfRR: number[] | null = null
  ): number {
    void camera;
    void thisNode;
    void flags;
    let localPdf: number;

    if (this.unitsActive) {
      localPdf = 1.0;
    }
    else {
      if (this.lightList === null) {
        return 0.0;
      }
      const position = newNode.hit.getPoint();
      localPdf = this.lightList.evalPdf(newNode.hit.getPatch() as Patch, position, epsilon);
    }

    if ((newNode.hit.getPatch() as Patch).hasZeroVertices()) {
      let pdfDir: number;
      if ((newNode.hit.getPatch() as Patch).material === null || !(newNode.hit.getPatch() as Patch).material!.hasEmission()) {
        pdfDir = 0.0;
      }
      else {
        const outPdfDir = [0.0];
        (newNode.hit.getPatch() as Patch).material!.emissionEvaluate(
          null,
          newNode.getInDirF(),
          ScatteringComponent.DIFFUSE | ScatteringComponent.GLOSSY | ScatteringComponent.SPECULAR,
          outPdfDir
        );
        pdfDir = outPdfDir[0]!;
      }

      localPdf *= pdfDir;
    }
    else {
      if (localPdf >= epsilon && (newNode.hit.getPatch() as Patch).getArea() > epsilon) {
        localPdf = localPdf / (newNode.hit.getPatch() as Patch).getArea();
      }
      else {
        localPdf = 0.0;
      }
    }

    if (pdf !== null && pdf.length > 0) {
      pdf[0] = localPdf;
    }
    if (pdfRR !== null && pdfRR.length > 0) {
      pdfRR[0] = 1.0;
    }

    return localPdf;
  }
}
