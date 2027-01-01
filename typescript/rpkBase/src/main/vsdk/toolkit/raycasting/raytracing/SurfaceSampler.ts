import { ColorRgbMutable } from "@vitral/base/vsdk/toolkit/common/color/ColorRgbMutable";
import { Vector3Dd } from "@vitral/base/vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd";
import type { PhongMaterial } from "@vitral/base/vsdk/toolkit/environment/material/PhongMaterial";
import type { ColorRgb } from "@vitral/base/vsdk/toolkit/common/color/ColorRgb";
import { RayHitFlag } from "../../environment/geometry/elements/RayHitFlag";
import { RpkBackground } from "../../scene/RpkBackground";
import { CameraRaySampler } from "@vitral/base/vsdk/toolkit/environment/camera/CameraRaySampler";
import { SceneQuery } from "../../scene/SceneQuery";
import type { SceneQueryWorkspace } from "../../scene/SceneQuery";
import { RpkRayHit } from "../../environment/geometry/elements/RpkRayHit";
import { BsdfComp } from "../common/BsdfComp";
import { PathRayType } from "@vitral/base/vsdk/toolkit/render/sampling/PathRayType";
import { SimpleRaytracingPathNode } from "../common/SimpleRaytracingPathNode";
import { Sampler } from "./Sampler";
import { ScatteringComponent } from "@vitral/base/vsdk/toolkit/environment/material/ScatteringComponent";

export abstract class SurfaceSampler extends Sampler {
  protected computeFromNextPdf: boolean;
  protected computeBsdfComponents: boolean;

  public constructor() {
    super();
    this.computeFromNextPdf = false;
    this.computeBsdfComponents = false;
  }

  protected static DetermineRayType(
    thisNode: SimpleRaytracingPathNode,
    newNode: SimpleRaytracingPathNode,
    dir: Vector3Dd
  ): void {
    const cosThisPatch = dir.dotProduct(thisNode.getNormal());

    if (cosThisPatch < 0.0) {
      if ((thisNode.hit.getFlags() & RayHitFlag.BACK) !== 0) {
        thisNode.setRayType(PathRayType.LEAVES);
      }
      else {
        thisNode.setRayType(PathRayType.ENTERS);
      }

      newNode.inBsdf = thisNode.outBsdf;
    }
    else {
      thisNode.setRayType(PathRayType.REFLECTS);
      newNode.inBsdf = thisNode.inBsdf;
    }
  }

  public DoBsdfEval(
    bsdf: PhongMaterial | null,
    hit: RpkRayHit,
    inBsdf: PhongMaterial | null,
    outBsdf: PhongMaterial | null,
    incoming: Vector3Dd,
    outgoing: Vector3Dd,
    flags: number,
    bsdfComp: BsdfComp | null,
    epsilon: number
  ): ColorRgbMutable {
    const ok = [false];
    const context = hit.shadingPoint(ok, epsilon);

    if (bsdfComp !== null) {
      bsdfComp.Clear();
    }
    if (bsdf === null) {
      return new ColorRgbMutable(0.0, 0.0, 0.0);
    }

    if (this.computeBsdfComponents) {
      const componentArray = new Array<ColorRgb>(ScatteringComponent.SCATTERING_COMPONENTS);
      const radiance = bsdf.scatteringEvaluateComponents(context, inBsdf, outBsdf, incoming, outgoing, flags, componentArray);
      if (bsdfComp !== null) {
        for (let i = 0; i < ScatteringComponent.SCATTERING_COMPONENTS; i++) {
          bsdfComp.asArray()[i] = new ColorRgbMutable(componentArray[i]!);
        }
      }
      return new ColorRgbMutable(radiance);
    }

    return new ColorRgbMutable(bsdf.scatteringEvaluate(context, inBsdf, outBsdf, incoming, outgoing, flags));
  }

  public abstract override sample(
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
    doRR?: boolean,
    flags?: number
  ): boolean;

  public abstract override evalPDF(
    camera: CameraRaySampler,
    thisNode: SimpleRaytracingPathNode,
    newNode: SimpleRaytracingPathNode,
    epsilon: number,
    flags?: number,
    probabilityDensityFunction?: number[] | null,
    probabilityDensityFunctionRR?: number[] | null
  ): number;

  public abstract EvalPDFPrev(
    prevNode: SimpleRaytracingPathNode,
    thisNode: SimpleRaytracingPathNode,
    newNode: SimpleRaytracingPathNode,
    flags: number,
    probabilityDensityFunction: number[] | null,
    probabilityDensityFunctionRR: number[] | null,
    epsilon: number
  ): number;

  public SetComputeFromNextPdf(computeFromNextPdf: boolean): void {
    this.computeFromNextPdf = computeFromNextPdf;
  }

  public SetComputeBsdfComponents(computeBsdfComponents: boolean): void {
    this.computeBsdfComponents = computeBsdfComponents;
  }
}
