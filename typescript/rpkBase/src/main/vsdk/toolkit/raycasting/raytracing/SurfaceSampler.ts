import { ColorRgbMutable } from "../../common/color/ColorRgbMutable";
import { Vector3Dd } from "vitral/dist/vsdk/toolkit/common/linealAlgebra/Vector3Dd";
import { PhongBidirectionalScatteringDistributionFunction } from "../../material/PhongBidirectionalScatteringDistributionFunction";
import { RayHitFlag } from "../../environment/geometry/elements/RayHitFlag";
import { Background } from "../../scene/Background";
import { Camera } from "../../scene/Camera";
import { SceneQuery } from "../../scene/SceneQuery";
import type { SceneQueryWorkspace } from "../../scene/SceneQuery";
import { RpkRayHit } from "../../environment/geometry/elements/RpkRayHit";
import { BsdfComp } from "../common/BsdfComp";
import { PathRayType } from "../common/PathRayType";
import { SimpleRaytracingPathNode } from "../common/SimpleRaytracingPathNode";
import { Sampler } from "./Sampler";
import { BsdfComponentInfo } from "../../material/BsdfComponentInfo";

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
    bsdf: PhongBidirectionalScatteringDistributionFunction | null,
    hit: RpkRayHit,
    inBsdf: PhongBidirectionalScatteringDistributionFunction | null,
    outBsdf: PhongBidirectionalScatteringDistributionFunction | null,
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
      const componentArray = new Array<ColorRgbMutable>(BsdfComponentInfo.BSDF_COMPONENTS);
      for (let i = 0; i < BsdfComponentInfo.BSDF_COMPONENTS; i++) {
        componentArray[i] = new ColorRgbMutable(0.0, 0.0, 0.0);
      }
      const radiance = bsdf.bsdfEvalComponents(
        context, inBsdf, outBsdf, incoming, outgoing, flags, componentArray);
      if (bsdfComp !== null) {
        for (let i = 0; i < BsdfComponentInfo.BSDF_COMPONENTS; i++) {
          bsdfComp.asArray()[i] = componentArray[i]!;
        }
      }
      return radiance;
    }

    return bsdf.evaluate(context, inBsdf, outBsdf, incoming, outgoing, flags);
  }

  public abstract override sample(
    camera: Camera,
    sceneQuery: SceneQuery,
    sceneSceneQueryWorkspace: SceneQueryWorkspace,
    sceneBackground: Background | null,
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
    camera: Camera,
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
