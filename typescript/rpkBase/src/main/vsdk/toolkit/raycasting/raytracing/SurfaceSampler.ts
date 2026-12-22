import { ColorRgbMutable } from "../../common/color/ColorRgbMutable";
import { Vector3Dd } from "@vitral/base/vsdk/toolkit/common/linealAlgebra/Vector3Dd";
import type { PhongMaterial } from "@vitral/base/vsdk/toolkit/environment/material/PhongMaterial";
import type { ColorRgb } from "@vitral/base/vsdk/toolkit/common/color/ColorRgb";
import { RayHitFlag } from "../../environment/geometry/elements/RayHitFlag";
import { RpkBackground } from "../../scene/RpkBackground";
import { CameraRaySampler } from "@vitral/base/vsdk/toolkit/environment/camera/CameraRaySampler";
import { SceneQuery } from "../../scene/SceneQuery";
import type { SceneQueryWorkspace } from "../../scene/SceneQuery";
import { RpkRayHit } from "../../environment/geometry/elements/RpkRayHit";
import { BsdfComp } from "../common/BsdfComp";
import { PathRayType } from "../common/PathRayType";
import { SimpleRaytracingPathNode } from "../common/SimpleRaytracingPathNode";
import { Sampler } from "./Sampler";
import { ScatteringComponent } from "@vitral/base/vsdk/toolkit/environment/material/ScatteringComponent";

export abstract class SurfaceSampler extends Sampler {
  protected m_computeFromNextPdf: boolean;
  protected m_computeBsdfComponents: boolean;

  public constructor() {
    super();
    this.m_computeFromNextPdf = false;
    this.m_computeBsdfComponents = false;
  }

  protected static DetermineRayType(
    thisNode: SimpleRaytracingPathNode,
    newNode: SimpleRaytracingPathNode,
    dir: Vector3Dd
  ): void {
    const cosThisPatch = dir.dotProduct(thisNode.m_normal);

    if (cosThisPatch < 0.0) {
      if ((thisNode.m_hit.getFlags() & RayHitFlag.BACK) !== 0) {
        thisNode.m_rayType = PathRayType.LEAVES;
      }
      else {
        thisNode.m_rayType = PathRayType.ENTERS;
      }

      newNode.m_inBsdf = thisNode.m_outBsdf;
    }
    else {
      thisNode.m_rayType = PathRayType.REFLECTS;
      newNode.m_inBsdf = thisNode.m_inBsdf;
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

    if (this.m_computeBsdfComponents) {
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
    this.m_computeFromNextPdf = computeFromNextPdf;
  }

  public SetComputeBsdfComponents(computeBsdfComponents: boolean): void {
    this.m_computeBsdfComponents = computeBsdfComponents;
  }
}
