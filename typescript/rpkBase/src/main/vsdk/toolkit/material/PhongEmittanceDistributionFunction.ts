import { ColorRgbMutable } from "../common/color/ColorRgbMutable";
import type { ColorRgb } from "vitral/dist/vsdk/toolkit/common/color/ColorRgb";
import type { Vector3Dd } from "vitral/dist/vsdk/toolkit/common/linealAlgebra/Vector3Dd";
import type { PhongMaterial } from "vitral/dist/vsdk/toolkit/environment/material/PhongMaterial";
import type { SurfaceShadingPoint } from "vitral/dist/vsdk/toolkit/environment/material/SurfaceShadingPoint";

/**
RenderPark's view of the self-emitted radiance distribution of a light
source material: every function answers through the VITRAL PhongMaterial,
whose emission lobe is the model (plan step 2b).

Read-only after construction; does not own the PhongMaterial.

TypeScript: the colors are returned as RenderPark's ColorRgbMutable, which
stands for the mutable Java ColorRgb the callers update in place.
*/
export class PhongEmittanceDistributionFunction {
  private readonly material: PhongMaterial;

  public constructor(inMaterial: PhongMaterial) {
    this.material = inMaterial;
  }

  /** Emittance (self-emitted radiant exitance) [W / m^2] of the components in flags */
  public phongEmittance(point: SurfaceShadingPoint | null, flags: number): ColorRgbMutable {
    void point;
    return new ColorRgbMutable(this.material.emittance(flags));
  }

  /**
  Exitant radiance [W / m^2 sr] into the direction out; when
  probabilityDensityFunction is not null, the density of out under
  phongEdfSample goes there
  */
  public phongEdfEval(
    point: SurfaceShadingPoint | null,
    out: Vector3Dd,
    flags: number,
    probabilityDensityFunction: number[] | null
  ): ColorRgbMutable {
    return new ColorRgbMutable(this.material.emissionEvaluate(point, out, flags, probabilityDensityFunction));
  }

  /**
  Samples an emitted direction; the radiance along it (into
  selfEmittedRadiance) and its density go to the non-null arguments
  */
  public phongEdfSample(
    point: SurfaceShadingPoint | null,
    flags: number,
    xi1: number,
    xi2: number,
    selfEmittedRadiance: ColorRgbMutable | null,
    probabilityDensityFunction: number[] | null
  ): Vector3Dd {
    const radiance: ColorRgb[] | null = selfEmittedRadiance !== null ? [] : null;
    const direction = this.material.emissionSample(
      point, flags, xi1, xi2, radiance, probabilityDensityFunction);
    if (selfEmittedRadiance !== null) {
      const value = radiance![0]!;
      selfEmittedRadiance.set(value.getR(), value.getG(), value.getB());
    }
    return direction;
  }
}
