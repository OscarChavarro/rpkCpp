import { ColorRgbMutable } from "@vitral/base/vsdk/toolkit/common/color/ColorRgbMutable";
import { Patch } from "./Patch";

/**
Scattered power and emittance of the material of a Patch
*/
export class PatchRadiometry {
  /**
  Scattered power of the patch's material for the requested BSDF components:
  the VITRAL PhongMaterial's integrated reflectance and transmittance, which
  does not vary over the patch (textures are not supported). A patch without
  material scatters nothing.
  */
  public static averageNormalAlbedo(patch: Patch, components: number): ColorRgbMutable {
    const material = patch.material;
    if (material === null) {
      return new ColorRgbMutable(0.0, 0.0, 0.0);
    }
    return new ColorRgbMutable(material.scatteredPower(components, null));
  }

  /**
  Emittance of the patch's material for the requested components, which does
  not vary over the patch. A patch without material emits nothing.
  */
  public static averageEmittance(patch: Patch, components: number): ColorRgbMutable {
    const material = patch.material;
    if (material === null) {
      return new ColorRgbMutable(0.0, 0.0, 0.0);
    }
    return new ColorRgbMutable(material.emittance(components));
  }
}
