import { Vector3Dd } from "@vitral/base/vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd";
import { RayHitFlag } from "../../environment/geometry/elements/RayHitFlag";
import { RpkBackground } from "../../scene/RpkBackground";
import { CameraRaySampler } from "@vitral/base/vsdk/toolkit/environment/camera/CameraRaySampler";
import { SceneQuery } from "../../scene/SceneQuery";
import type { SceneQueryWorkspace } from "../../scene/SceneQuery";
import { Patch } from "../../environment/geometry/elements/Patch";
import { PathRayType } from "@vitral/base/vsdk/toolkit/render/sampling/PathRayType";
import { SimpleRaytracingPathNode } from "../common/SimpleRaytracingPathNode";
import { NextEventSampler } from "../raytracing/NextEventSampler";
import { LightList } from "./LightList";
import { VSDK } from "@vitral/base/vsdk/toolkit/common/VSDK";
import { ScatteringComponent } from "@vitral/base/vsdk/toolkit/environment/material/ScatteringComponent";

export class ImportantLightSampler extends NextEventSampler {
  private lightList: LightList | null;

  public constructor(inLightList: LightList | null) {
    super();
    this.lightList = inLightList;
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

    if (this.lightList === null || thisNode === null) {
      return false;
    }

    const localX1 = [x1];
    const outPdfLight = [0.0];
    if ((thisNode.hit.getFlags() & RayHitFlag.BACK) !== 0) {
      if (thisNode.outBsdf === null) {
        let invNormal = new Vector3Dd();

        invNormal = thisNode.getNormal().multiply(-1.0);

        const position = thisNode.hit.getPoint();
        light = this.lightList.sampleImportant(position, invNormal, localX1, outPdfLight, epsilon);
      }
      else {
        light = null;
      }
    }
    else if (thisNode.inBsdf === null) {
      const position = thisNode.hit.getPoint();
      light = this.lightList.sampleImportant(position, thisNode.getNormal(), localX1, outPdfLight, epsilon);
    }
    else {
      light = null;
    }

    x1 = localX1[0]!;
    pdfLight = outPdfLight[0]!;

    if (light === null) {
      return false;
    }

    if (light.hasZeroVertices()) {
      const pdf = [0.0];
      let dir = new Vector3Dd(0.0, 0.0, 0.0);

      if (light.material !== null && light.material.hasEmission()) {
        dir = light.material.emissionSample(null, flags, x1, x2, null, pdf);
      }

      point = thisNode.hit.getPoint().add(dir);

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
    void flags;
    let localPdf: number;
    let pdfDir: number;

    if (this.lightList === null) {
      return 0.0;
    }
    const newPosition = newNode.hit.getPoint();
    const thisPosition = thisNode.hit.getPoint();
    localPdf = this.lightList.evalPdfImportant(
      newNode.hit.getPatch() as Patch,
      newPosition,
      thisPosition,
      thisNode.getNormal(), epsilon
    );

    if ((newNode.hit.getPatch() as Patch).hasZeroVertices()) {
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
