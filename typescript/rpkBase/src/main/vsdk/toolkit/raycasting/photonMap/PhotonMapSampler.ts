/**
A sampler specifically designed for use with photon maps.
Specular materials are treated as Fresnel reflectors/refractors.

NO DIFFUSE OR GLOSSY TRANSMITTING SURFACES SUPPORTED YET!
*/

import { ColorRgbMutable } from "@vitral/base/vsdk/toolkit/common/color/ColorRgbMutable";
import { Logger as VsdkLogger } from "@vitral/base/vsdk/toolkit/common/logging/Logger";
import { CoordinateSystem } from "@vitral/base/vsdk/toolkit/mathCore/linealAlgebra/CoordinateSystem";
import { Vector3Dd } from "@vitral/base/vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd";
import type { PhongMaterial } from "@vitral/base/vsdk/toolkit/environment/material/PhongMaterial";
import { RpkBackground } from "../../scene/RpkBackground";
import { CameraRaySampler } from "@vitral/base/vsdk/toolkit/environment/camera/CameraRaySampler";
import { SceneQuery } from "../../scene/SceneQuery";
import type { SceneQueryWorkspace } from "../../scene/SceneQuery";
import { RpkRayHit } from "../../environment/geometry/elements/RpkRayHit";
import { PathRayType } from "@vitral/base/vsdk/toolkit/render/sampling/PathRayType";
import { SimpleRaytracingPathNode } from "../common/SimpleRaytracingPathNode";
import { BsdfSampler } from "../raytracing/BsdfSampler";
import { PhotonMap } from "./PhotonMap";
import { VSDK } from "@vitral/base/vsdk/toolkit/common/VSDK";
import { ScatteringComponent } from "@vitral/base/vsdk/toolkit/environment/material/ScatteringComponent";
import { ScatteringFrame } from "@vitral/base/vsdk/toolkit/environment/material/ScatteringFrame";

/**
This is a hack to get fresnel factors for perfect specular reflection and refraction
*/
export class PhotonMapSampler extends BsdfSampler {
  private photonMap: PhotonMap | null;

  public constructor() {
    super();
    this.photonMap = null;
  }

  /**
Returns true a component was chosen, false if absorbed
*/
  private static chooseComponent(
    flags1: number,
    flags2: number,
    bsdf: PhongMaterial | null,
    hit: RpkRayHit,
    doRR: boolean,
    x: number[],
    probabilityDensityFunction: number[],
    chose1: boolean[],
    epsilon: number
  ): boolean {
    const shadingPointOk = [false];
    hit.shadingPoint(shadingPointOk, epsilon); // Only whether the shading normal is known matters
    if (!shadingPointOk[0]) {
      return false;
    }

    let color = new ColorRgbMutable();
    let power1: number;
    let power2: number;
    let totalPower: number;

    // Choose between flags1 or flags2 scattering
    color.clear();
    if (bsdf !== null) {
      color = new ColorRgbMutable(bsdf.scatteredPower(flags1, null));
    }
    power1 = color.average();

    color = new ColorRgbMutable();
    color.clear();
    if (bsdf !== null) {
      color = new ColorRgbMutable(bsdf.scatteredPower(flags2, null));
    }
    power2 = color.average();

    totalPower = power1 + power2;

    if (totalPower < epsilon) {
      return false;
    }

    if (!doRR) {
      power1 /= totalPower;
      power2 /= totalPower;
      totalPower = 1.0;
    }

    if (x[0]! < power1) {
      chose1[0] = true;
      probabilityDensityFunction[0] = power1;
      x[0] = x[0]! / power1;
    }
    else if (x[0]! < totalPower) {
      chose1[0] = false;
      probabilityDensityFunction[0] = power2;
      x[0] = (x[0]! - power1) / power2;
    }
    else {
      return false;
    }

    return true;
  }

  // Sample : newNode gets filled, others may change
  // Return true if the node was filled in, false if path Ends
  // When path ends (absorption) the type of thisNode is adjusted to 'Ends'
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
    const bsdf = thisNode.useBsdf;
    const sChosen = [false];
    const pdfChoice = [0.0];
    let sFlagMask: number;

    const sFLAGS = ScatteringComponent.SCATTERING_SPECULAR;
    const gdFLAGS = ScatteringComponent.REFLECTION_GLOSSY | ScatteringComponent.REFLECTION_DIFFUSE;

    if (flags === ScatteringComponent.REFLECTION_SPECULAR) {
      sFlagMask = sFLAGS;
    }
    else {
      sFlagMask = flags;
    }

    const x2a = [x2];
    if (!PhotonMapSampler.chooseComponent(
      sFLAGS & sFlagMask,
      gdFLAGS & flags,
      bsdf,
      thisNode.hit,
      doRR,
      x2a,
      pdfChoice,
      sChosen, epsilon
    )) {
      return false;
    }

    let ok: boolean;

    if (sChosen[0]) {
      ok = this.fresnelSample(sceneQuery, sceneSceneQueryWorkspace, sceneBackground, prevNode, thisNode, newNode, x2a[0]!, flags, epsilon);
    }
    else {
      flags = gdFLAGS & flags;
      ok = this.gdSample(camera, sceneQuery, sceneSceneQueryWorkspace, sceneBackground, prevNode, thisNode, newNode, x1, x2a[0]!, flags, epsilon);
    }

    if (ok) {
      newNode.setPdfFromPrev(newNode.getPdfFromPrev() * pdfChoice[0]!);
      newNode.setAccUsedComponents(thisNode.getAccUsedComponents() | thisNode.getUsedComponents());
    }

    return ok;
  }

  /**
The Fresnel sampler works as follows:
1. Index of refractions are taken
2. Reflectance and Transmittance values are taken. Normally one of the two
   would be zero.
2b. Complex index of refraction, converted into geometric iof
3. Perfect reflected and refracted (if necessary) directions are computed
4. cosines and fresnel formulas are computed
5. reflection or refraction is chosen
6. fresnel reflection/refraction multiplied by appropriate scattering powers
7. node filled in.
*/
  private static bsdfGeometricIOR(bsdf: PhongMaterial | null, epsilon: number): number {
    if (bsdf === null) {
      return 1.0; // Vacuum
    }

    // Convert to geometric IOR if necessary
    return bsdf.getRefractionIndexImaginary() > epsilon ? bsdf.getGeometricRefractionIndex() : bsdf.getRefractionIndex();
  }

  private static chooseFresnelDirection(
    thisNode: SimpleRaytracingPathNode,
    flags: number,
    x2: number,
    dir: Vector3Dd[], // One-element holder (C++ `Vector3Dd *`)
    pdfDir: number[],
    scatteringColor: ColorRgbMutable,
    doCosInverse: boolean[],
    epsilon: number
  ): boolean {
    const ncIn = PhotonMapSampler.bsdfGeometricIOR(thisNode.inBsdf, epsilon);
    const ncOut = PhotonMapSampler.bsdfGeometricIOR(thisNode.outBsdf, epsilon);

    const bsdf = thisNode.useBsdf;
    const shadingPointOk = [false];
    thisNode.hit.shadingPoint(shadingPointOk, epsilon); // Only whether the shading normal is known matters
    if (!shadingPointOk[0]) {
      return false;
    }
    let reflectance = new ColorRgbMutable();
    reflectance.clear();
    if (bsdf !== null) {
      reflectance = new ColorRgbMutable(bsdf.scatteredPower(ScatteringComponent.SPECULAR, null));
    }

    let transmittance = new ColorRgbMutable();
    transmittance.clear();
    if (bsdf !== null) {
      transmittance = new ColorRgbMutable(bsdf.scatteredPower(ScatteringComponent.SPECULAR, null));
    }

    const reflective = reflectance.average() > epsilon;
    const trans = transmittance.average() > epsilon;

    if (reflective && trans) {
      VsdkLogger.reportMessage(null, VsdkLogger.ERROR, "FresnelFactor", "Cannot deal with simultaneous reflective & transit materials");
      return false;
    }

    let cosI: number;
    let cost: number;
    let F: number;
    const tir = [false];
    let reflectedDir = new Vector3Dd();
    let refractedDir = new Vector3Dd();

    if (reflective) {
      if ((flags & ScatteringComponent.REFLECTION_SPECULAR) !== 0) {
        F = 1.0;
        reflectedDir = ScatteringFrame.idealReflection(thisNode.getInDirT(), thisNode.getNormal());
        cosI = thisNode.getNormal().dotProduct(thisNode.getInDirF());
        if (cosI < 0) {
          VsdkLogger.reportMessage(null, VsdkLogger.ERROR, "fresnelSample", "cosI < 0");
        }
      }
      else {
        F = 0.0;
      }
    }
    else {
      refractedDir = ScatteringFrame.idealRefraction(
        thisNode.getInDirT(), thisNode.getNormal(), ncIn, ncOut, tir);

      if (!tir[0]) {
        reflectedDir = ScatteringFrame.idealReflection(thisNode.getInDirT(), thisNode.getNormal());
      }

      cosI = thisNode.getNormal().dotProduct(thisNode.getInDirF());

      if (cosI < 0) {
        VsdkLogger.reportMessage(null, VsdkLogger.ERROR, "fresnelSample", "cosI < 0");
      }

      if (!tir[0]) {
        cost = -thisNode.getNormal().dotProduct(refractedDir);

        if (cost < 0) {
          VsdkLogger.reportMessage(null, VsdkLogger.ERROR, "fresnelSample", "cost < 0");
        }

        const nt = ncOut;
        const ni = ncIn;

        const rParallel = (nt * cosI - ni * cost) / (nt * cosI + ni * cost);
        const rPerpendicular = (ni * cosI - nt * cost) / (ni * cosI + nt * cost);

        F = 0.5 * (rParallel * rParallel + rPerpendicular * rPerpendicular);
      }
      else {
        F = 0.0;
      }
    }

    let T = 1.0 - F;
    let reflected: boolean;

    let sum = 0.0;

    if ((flags & ScatteringComponent.TRANSMISSION_SPECULAR) !== 0) {
      sum += T;
    }
    else {
      T = 0.0;
    }

    if ((flags & ScatteringComponent.REFLECTION_SPECULAR) !== 0) {
      sum += F;
    }
    else {
      F = 0.0;
    }

    if (sum < epsilon) {
      return false;
    }

    if (x2 < T / sum) {
      reflected = false;
      dir[0] = refractedDir;
      pdfDir[0] = T / sum;
    }
    else {
      reflected = true;
      dir[0] = reflectedDir;
      pdfDir[0] = F / sum;
    }

    if (reflected) {
      if (reflective) {
        scatteringColor.scaledCopy(F, reflectance);
        doCosInverse[0] = false;
      }
      else {
        scatteringColor.scaledCopy(F, transmittance);
        doCosInverse[0] = true;
      }
    }
    else {
      scatteringColor.scaledCopy(T, transmittance);
      doCosInverse[0] = true;
    }

    return true;
  }

  private fresnelSample(
    sceneQuery: SceneQuery,
    sceneSceneQueryWorkspace: SceneQueryWorkspace,
    sceneBackground: RpkBackground | null,
    prevNode: SimpleRaytracingPathNode | null,
    thisNode: SimpleRaytracingPathNode,
    newNode: SimpleRaytracingPathNode,
    x2: number,
    flags: number,
    epsilon: number
  ): boolean {
    const dirHolder = [new Vector3Dd()];
    const pdfDir = [0.0];
    const doCosInverse = [false];
    const scatteringColor = new ColorRgbMutable();

    if (!PhotonMapSampler.chooseFresnelDirection(thisNode, flags, x2, dirHolder, pdfDir, scatteringColor, doCosInverse, epsilon)) {
      return false;
    }
    const dir = dirHolder[0]!;

    PhotonMapSampler.DetermineRayType(thisNode, newNode, dir);

    if (!this.sampleTransfer(sceneQuery, sceneSceneQueryWorkspace, sceneBackground, thisNode, newNode, dir, pdfDir[0]!, epsilon)) {
      thisNode.setRayType(PathRayType.STOPS);
      return false;
    }

    if (doCosInverse[0]) {
      const cosB = globalThis.Math.abs(newNode.hit.getNormal().dotProduct(newNode.getInDirT()));
      thisNode.getBsdfEval().scaleInverse(cosB, scatteringColor);
    }
    else {
      thisNode.getBsdfEval().set(scatteringColor.getRed(), scatteringColor.getGreen(), scatteringColor.getBlue());
    }

    if (this.computeFromNextPdf && prevNode !== null) {
      VsdkLogger.reportMessage(this, VsdkLogger.WARNING, "FresnelSampler", "FromNextPdf not supported");
    }

    if (thisNode.getRayType() === PathRayType.REFLECTS) {
      thisNode.setUsedComponents(ScatteringComponent.REFLECTION_SPECULAR);
    }
    else {
      thisNode.setUsedComponents(ScatteringComponent.TRANSMISSION_SPECULAR);
    }

    return true;
  }

  private gdSample(
    camera: CameraRaySampler,
    sceneQuery: SceneQuery,
    sceneSceneQueryWorkspace: SceneQueryWorkspace,
    sceneBackground: RpkBackground | null,
    prevNode: SimpleRaytracingPathNode | null,
    thisNode: SimpleRaytracingPathNode,
    newNode: SimpleRaytracingPathNode,
    x1: number,
    x2: number,
    flags: number,
    epsilon: number
  ): boolean {
    let ok: boolean;
    const x1Holder = [x1];
    const x2Holder = [x2];

    if (this.photonMap === null) {
      ok = super.sample(camera, sceneQuery, sceneSceneQueryWorkspace, sceneBackground, prevNode, thisNode, newNode, x1, x2, epsilon, false, flags);
      thisNode.setUsedComponents(flags);
      return ok;
    }

    // -- Currently NEVER reached!

    const bsdf = thisNode.useBsdf;
    const dChosen = [false];
    const pdfChoice = [0.0];

    if (!PhotonMapSampler.chooseComponent(
      ScatteringComponent.REFLECTION_DIFFUSE & flags,
      ScatteringComponent.REFLECTION_GLOSSY & flags,
      bsdf,
      thisNode.hit,
      false,
      x1Holder,
      pdfChoice,
      dChosen, epsilon
    )) {
      return false;
    }

    const coord = new CoordinateSystem();
    let glossyExponent: number;

    if (dChosen[0]) {
      coord.setFromZAxis(thisNode.getNormal(), epsilon);
      glossyExponent = 1;
      flags = ScatteringComponent.REFLECTION_DIFFUSE;
    }
    else {
      flags = ScatteringComponent.REFLECTION_GLOSSY;
      VsdkLogger.reportMessage(this, VsdkLogger.ERROR, "PhotonMapSampler::gdSample", "Not done yet");
      return false;
    }

    const photonMapPdf = this.photonMap.sample(thisNode.hit.getPoint(), x1Holder, x2Holder, coord, flags, epsilon, glossyExponent);

    ok = super.sample(
      camera,
      sceneQuery,
      sceneSceneQueryWorkspace,
      sceneBackground,
      prevNode,
      thisNode,
      newNode,
      x1Holder[0]!,
      x2Holder[0]!,
      epsilon,
      false,
      flags
    );

    if (ok) {
      newNode.setPdfFromPrev(newNode.getPdfFromPrev() * (pdfChoice[0]! * photonMapPdf));
      thisNode.setUsedComponents(flags);
    }

    return ok;
  }
}
