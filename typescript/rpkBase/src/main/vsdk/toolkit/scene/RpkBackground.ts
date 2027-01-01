import { ColorRgbMutable } from "@vitral/base/vsdk/toolkit/common/color/ColorRgbMutable";
import { Vector3Dd } from "@vitral/base/vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd";
import { Patch } from "../environment/geometry/elements/Patch";

export class RpkBackground {
  public bkgPatch: Patch | null;

  public constructor() {
    this.bkgPatch = null;
  }

  public radiance(
    position: Vector3Dd,
    direction: Vector3Dd,
    probabilityDensityFunction: number[] | null
  ): ColorRgbMutable {
    if (probabilityDensityFunction !== null && probabilityDensityFunction.length > 0) {
      probabilityDensityFunction[0] = 0.0;
    }
    const black = new ColorRgbMutable();
    black.setMonochrome(0.0);
    void position;
    void direction;
    return black;
  }

  public sample(
    position: Vector3Dd,
    xi1: number,
    xi2: number,
    radianceValue: ColorRgbMutable | null,
    probabilityDensityFunction: number[] | null
  ): Vector3Dd {
    if (radianceValue !== null) {
      radianceValue.setMonochrome(0.0);
    }
    if (probabilityDensityFunction !== null && probabilityDensityFunction.length > 0) {
      probabilityDensityFunction[0] = 0.0;
    }
    void position;
    void xi1;
    void xi2;
    return new Vector3Dd();
  }

  public power(position: Vector3Dd): ColorRgbMutable {
    const black = new ColorRgbMutable();
    black.setMonochrome(0.0);
    void position;
    return black;
  }

  public static backgroundRadiance(
    bkg: RpkBackground | null,
    position: Vector3Dd,
    direction: Vector3Dd,
    probabilityDensityFunction: number[] | null
  ): ColorRgbMutable {
    if (bkg === null) {
      const black = new ColorRgbMutable();
      black.setMonochrome(0.0);
      return black;
    }
    return bkg.radiance(position, direction, probabilityDensityFunction);
  }

  public static backgroundPower(bkg: RpkBackground | null, position: Vector3Dd): ColorRgbMutable {
    if (bkg === null) {
      const black = new ColorRgbMutable();
      black.setMonochrome(0.0);
      return black;
    }
    return bkg.power(position);
  }
}
