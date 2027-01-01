import { RpkBackground } from "../../scene/RpkBackground";
import { CameraRaySampler } from "@vitral/base/vsdk/toolkit/environment/camera/CameraRaySampler";
import { SceneQuery } from "../../scene/SceneQuery";
import type { SceneQueryWorkspace } from "../../scene/SceneQuery";
import { SimpleRaytracingPathNode } from "../common/SimpleRaytracingPathNode";
import { SurfaceSampler } from "./SurfaceSampler";
import { ColorRgb } from "@vitral/base/vsdk/toolkit/common/color/ColorRgb";
import { ColorRgbMutable } from "@vitral/base/vsdk/toolkit/common/color/ColorRgbMutable";
import type { Vector3Dd } from "@vitral/base/vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd";
import { ScatteringComponent } from "@vitral/base/vsdk/toolkit/environment/material/ScatteringComponent";
import { ScatteringFrame } from "@vitral/base/vsdk/toolkit/environment/material/ScatteringFrame";
import { PathRayType } from "@vitral/base/vsdk/toolkit/render/sampling/PathRayType";

export class SpecularSampler extends SurfaceSampler {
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
    flags = 0
  ): boolean {
    void camera;
    void x2;
    void doRR;
    let dir: Vector3Dd;
    let pdfDir = 1.0;
    let reflect: boolean;

    // Choose a scattering mode : reflection vs. refraction
    let reflectance = new ColorRgb(0.0, 0.0, 0.0);
    if (thisNode.useBsdf !== null) {
      const shadingPointOk = [false];
      thisNode.hit.shadingPoint(shadingPointOk, epsilon); // Only whether the shading normal is known matters
      if (!shadingPointOk[0]) {
        return false;
      }
      reflectance = thisNode.useBsdf.scatteredPower(ScatteringComponent.reflectionComponents(flags), null);
    }
    let transmittance = new ColorRgb(0.0, 0.0, 0.0);
    if (thisNode.useBsdf !== null) {
      const shadingPointOk = [false];
      thisNode.hit.shadingPoint(shadingPointOk, epsilon); // Only whether the shading normal is known matters
      if (!shadingPointOk[0]) {
        return false;
      }
      transmittance = thisNode.useBsdf.scatteredPower(ScatteringComponent.transmissionComponents(flags), null);
    }

    const avgReflectance = reflectance.average();
    const avgTransmittance = transmittance.average();
    const avgScattering = avgReflectance + avgTransmittance;

    if (avgScattering < epsilon) {
      return false;
    }

    // Just using one of the random numbers for scatter mode choice
    if (x1 * avgScattering < avgReflectance) {
      // REFLECT
      reflect = true;
      pdfDir *= avgReflectance / avgScattering;

      dir = ScatteringFrame.idealReflection(thisNode.getInDirT(), thisNode.getNormal());
    }
    else {
      // REFRACT
      const dummyBoolean = [false];

      reflect = false;
      pdfDir *= avgTransmittance / avgScattering;

      // A null medium is vacuum
      const inIndex = thisNode.inBsdf === null ? 1.0 : thisNode.inBsdf.getRefractionIndex();
      const outIndex = thisNode.outBsdf === null ? 1.0 : thisNode.outBsdf.getRefractionIndex();

      dir = ScatteringFrame.idealRefraction(
        thisNode.getInDirT(),
        thisNode.getNormal(),
        inIndex,
        outIndex,
        dummyBoolean);
    }

    if (pdfDir < epsilon) {
      return false;
    }

    // Reflection Type, changes thisNode.rayType and newNode.inBsdf
    SurfaceSampler.DetermineRayType(thisNode, newNode, dir);

    // Transfer
    if (!this.sampleTransfer(
      sceneQuery,
      sceneSceneQueryWorkspace,
      sceneBackground,
      thisNode,
      newNode,
      dir,
      pdfDir,
      epsilon)) {
      thisNode.setRayType(PathRayType.STOPS);
      return false;
    }

    // Fill in bsdf evaluation. This is just reflectance or transmittance
    // No components yet here !!
    if (reflect) {
      thisNode.setBsdfEval(new ColorRgbMutable(reflectance));
    }
    else {
      thisNode.setBsdfEval(new ColorRgbMutable(transmittance));
    }

    // Fill in probability for previous node, normally not yet used
    if (this.computeFromNextPdf && prevNode !== null) {
      const cosI = thisNode.getNormal().dotProduct(thisNode.getInDirF());

      // prevPdf : new->this->prev pdf evaluation
      // normal direction is handled by the evalPdf routine

      const pdfRR = avgScattering;
      const pdfDirI = pdfDir;

      prevNode.setRrPdfFromNext(pdfRR);
      prevNode.setPdfFromNext(thisNode.previousAreaDensity(pdfDirI, cosI));
    }

    return true; // Node filled in
  }

  public override evalPDF(
    camera: CameraRaySampler,
    thisNode: SimpleRaytracingPathNode,
    newNode: SimpleRaytracingPathNode,
    epsilon: number,
    flags = 0,
    probabilityDensityFunction: number[] | null = null,
    probabilityDensityFunctionRR: number[] | null = null
  ): number {
    void camera;
    void thisNode;
    void newNode;
    void flags;
    if (probabilityDensityFunction !== null && probabilityDensityFunction.length > 0) {
      probabilityDensityFunction[0] = 0.0;
    }
    if (probabilityDensityFunctionRR !== null && probabilityDensityFunctionRR.length > 0) {
      probabilityDensityFunctionRR[0] = 0.0;
    }
    return 0.0;
  }

  public override EvalPDFPrev(
    prevNode: SimpleRaytracingPathNode,
    thisNode: SimpleRaytracingPathNode,
    newNode: SimpleRaytracingPathNode,
    flags: number,
    probabilityDensityFunction: number[] | null,
    probabilityDensityFunctionRR: number[] | null,
    epsilon: number
  ): number {
    void prevNode;
    void thisNode;
    void newNode;
    void flags;
    if (probabilityDensityFunction !== null && probabilityDensityFunction.length > 0) {
      probabilityDensityFunction[0] = 0.0;
    }
    if (probabilityDensityFunctionRR !== null && probabilityDensityFunctionRR.length > 0) {
      probabilityDensityFunctionRR[0] = 0.0;
    }
    return 0.0;
  }
}
