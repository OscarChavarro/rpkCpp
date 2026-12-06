import { ColorRgbMutable } from "../common/color/ColorRgbMutable";
import type { ColorRgb } from "vitral/dist/vsdk/toolkit/common/color/ColorRgb";
import type { Vector3Dd } from "vitral/dist/vsdk/toolkit/common/linealAlgebra/Vector3Dd";
import type { PhongMaterial } from "vitral/dist/vsdk/toolkit/environment/material/PhongMaterial";
import type { SurfaceShadingPoint } from "vitral/dist/vsdk/toolkit/environment/material/SurfaceShadingPoint";
import { RefractionIndex } from "./RefractionIndex";

/**
RenderPark's view of the scattering of a material (its split BSDF: the
reflection, the transmission and the texture): the evaluation, sampling and
density functions the raytracers call, with RenderPark's argument types.
Every function replaces the media with their VITRAL materials and answers
through the VITRAL PhongMaterial; the scattering model itself lives in
VITRAL (plan step 2b). Component masks are ScatteringComponent's. The
material and the media are the ones of the RpkMaterials that own these views,
so a view identifies its material.

Read-only after construction; does not own the PhongMaterial.

TypeScript: the colors are returned as RenderPark's ColorRgbMutable, which
stands for the mutable Java ColorRgb the callers update in place.
*/
export class PhongBidirectionalScatteringDistributionFunction {
  private readonly material: PhongMaterial;

  private static mediumOf(bsdf: PhongBidirectionalScatteringDistributionFunction | null): PhongMaterial | null {
    return bsdf !== null ? bsdf.getMaterial() : null;
  }

  public constructor(inMaterial: PhongMaterial) {
    this.material = inMaterial;
  }

  public getMaterial(): PhongMaterial {
    return this.material;
  }

  /**
  Scattered power (diffuse/glossy/specular reflectance and/or transmittance) according to flags
  */
  public splitBsdfScatteredPower(point: SurfaceShadingPoint, flags: number): ColorRgbMutable {
    return new ColorRgbMutable(this.material.scatteredPower(
      flags, point.hasTextureCoordinate() ? point.getTextureCoordinate() : null));
  }

  public splitBsdfIsTextured(): boolean {
    return this.material.isTextured();
  }

  public indexOfRefraction(): RefractionIndex {
    return new RefractionIndex(this.material.getRefractionIndex(), this.material.getRefractionIndexImaginary());
  }

  public sample(
    point: SurfaceShadingPoint,
    inBsdf: PhongBidirectionalScatteringDistributionFunction | null,
    outBsdf: PhongBidirectionalScatteringDistributionFunction | null,
    inDirection: Vector3Dd,
    doRussianRoulette: number,
    flags: number,
    x1: number,
    x2: number,
    probabilityDensityFunction: number[]
  ): Vector3Dd {
    return this.material.scatteringSample(
      point, PhongBidirectionalScatteringDistributionFunction.mediumOf(inBsdf),
      PhongBidirectionalScatteringDistributionFunction.mediumOf(outBsdf), inDirection,
      doRussianRoulette !== 0, flags, x1, x2, probabilityDensityFunction);
  }

  public evaluate(
    point: SurfaceShadingPoint,
    inBsdf: PhongBidirectionalScatteringDistributionFunction | null,
    outBsdf: PhongBidirectionalScatteringDistributionFunction | null,
    inDirection: Vector3Dd,
    out: Vector3Dd,
    flags: number
  ): ColorRgbMutable {
    return new ColorRgbMutable(this.material.scatteringEvaluate(
      point, PhongBidirectionalScatteringDistributionFunction.mediumOf(inBsdf),
      PhongBidirectionalScatteringDistributionFunction.mediumOf(outBsdf),
      inDirection, out, flags));
  }

  public evaluateProbabilityDensityFunction(
    point: SurfaceShadingPoint,
    inBsdf: PhongBidirectionalScatteringDistributionFunction | null,
    outBsdf: PhongBidirectionalScatteringDistributionFunction | null,
    inDirection: Vector3Dd,
    out: Vector3Dd,
    flags: number,
    probabilityDensityFunction: number[],
    probabilityDensityFunctionRR: number[]
  ): void {
    this.material.scatteringDensity(
      point, PhongBidirectionalScatteringDistributionFunction.mediumOf(inBsdf),
      PhongBidirectionalScatteringDistributionFunction.mediumOf(outBsdf),
      inDirection, out, flags,
      probabilityDensityFunction, probabilityDensityFunctionRR);
  }

  public bsdfEvalComponents(
    point: SurfaceShadingPoint,
    inBsdf: PhongBidirectionalScatteringDistributionFunction | null,
    outBsdf: PhongBidirectionalScatteringDistributionFunction | null,
    inDirection: Vector3Dd,
    out: Vector3Dd,
    flags: number,
    colArray: ColorRgbMutable[]
  ): ColorRgbMutable {
    const components: ColorRgb[] = new Array<ColorRgb>(colArray.length);
    const result = this.material.scatteringEvaluateComponents(
      point, PhongBidirectionalScatteringDistributionFunction.mediumOf(inBsdf),
      PhongBidirectionalScatteringDistributionFunction.mediumOf(outBsdf),
      inDirection, out, flags, components);
    for (let i = 0; i < colArray.length; i++) {
      colArray[i] = new ColorRgbMutable(components[i]!);
    }
    return new ColorRgbMutable(result);
  }
}
