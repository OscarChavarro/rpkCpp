import { VSDK } from "vitral/dist/vsdk/toolkit/common/VSDK";
import type { ColorRgb } from "vitral/dist/vsdk/toolkit/common/color/ColorRgb";
import { Logger } from "vitral/dist/vsdk/toolkit/common/logging/Logger";
import type { PhongLobe } from "vitral/dist/vsdk/toolkit/environment/material/PhongLobe";
import { PhongMaterial } from "vitral/dist/vsdk/toolkit/environment/material/PhongMaterial";
import type { Texture } from "vitral/dist/vsdk/toolkit/environment/material/Texture";
import { PhongBidirectionalScatteringDistributionFunction } from "./PhongBidirectionalScatteringDistributionFunction";
import { PhongEmittanceDistributionFunction } from "./PhongEmittanceDistributionFunction";

/**
RenderPark material: the VITRAL PhongMaterial that holds its name, sidedness
and lobes and answers every integrated and directional query (plan steps 2a
and 2b), and the two RenderPark views of it the raytracers call, with
RenderPark's argument types: the scattering view (null when the material has no BSDF)
and the emission view (null when it does not emit). Each material has its
own views, so a view identifies its material (the raytracers use them as
media).
*/
export class RpkMaterial {
  private readonly texture: Texture | null; // Shared read-only by the PhongMaterial
  private readonly surfaceMaterial: PhongMaterial;
  private edf: PhongEmittanceDistributionFunction | null; // View, null when not emitting
  private bsdf: PhongBidirectionalScatteringDistributionFunction | null; // View, null without BSDF

  private static isBlack(c: ColorRgb): boolean {
    return globalThis.Math.abs(c.getR()) < VSDK.EPSILON
      && globalThis.Math.abs(c.getG()) < VSDK.EPSILON
      && globalThis.Math.abs(c.getB()) < VSDK.EPSILON;
  }

  /**
  Adopts the lobes (null for an absent one) and the texture. hasBsdf
  tells whether the material scatters at all (RenderPark's BSDF, possibly
  without reflection and transmission lobes); the refraction index is the
  transmission lobe's.
  */
  public constructor(
    inName: string | null,
    emission: PhongLobe | null,
    hasBsdf: boolean,
    reflection: PhongLobe | null,
    transmission: PhongLobe | null,
    inTexture: Texture | null,
    refractionIndexReal: number,
    refractionIndexImaginary: number,
    inSided: boolean
  ) {
    this.texture = inTexture;
    this.surfaceMaterial = new PhongMaterial(
      inName, reflection, transmission, emission, this.texture, inSided, refractionIndexReal, refractionIndexImaginary);
    this.edf = null;
    this.bsdf = null;
    if (emission !== null) {
      if (!RpkMaterial.isBlack(emission.getNonDiffuse())) {
        Logger.reportMessage("PhongEmittanceDistributionFunction", Logger.WARNING, "phongEdfCreate", "Non-diffuse light sources not yet implemented");
      }
      this.edf = new PhongEmittanceDistributionFunction(this.surfaceMaterial);
    }
    if (hasBsdf) {
      this.bsdf = new PhongBidirectionalScatteringDistributionFunction(this.surfaceMaterial);
    }
  }

  public getEdf(): PhongEmittanceDistributionFunction | null {
    return this.edf;
  }

  public getBsdf(): PhongBidirectionalScatteringDistributionFunction | null {
    return this.bsdf;
  }

  /** True for 1-sided surface, false for 2-sided, see mgf docs */
  public isSided(): boolean {
    return this.surfaceMaterial.isSided();
  }

  public getName(): string {
    return this.surfaceMaterial.getName();
  }

  public getSurfaceMaterial(): PhongMaterial {
    return this.surfaceMaterial;
  }
}
