import { ColorRgbMutable } from "@vitral/base/vsdk/toolkit/common/color/ColorRgbMutable";
import { ScatteringComponent } from "@vitral/base/vsdk/toolkit/environment/material/ScatteringComponent";

export class BsdfComp {

  public comp: ColorRgbMutable[];

  public constructor();
  /**
  Copy of the components of other (TypeScript: the colors are copied, as
  Clear and Fill change them in place)
  */
  public constructor(other: BsdfComp);
  public constructor(other?: BsdfComp) {
    this.comp = new Array<ColorRgbMutable>(ScatteringComponent.SCATTERING_COMPONENTS);
    for (let i = 0; i < ScatteringComponent.SCATTERING_COMPONENTS; i++) {
      this.comp[i] = other !== undefined ? new ColorRgbMutable(other.comp[i]!) : new ColorRgbMutable();
    }
  }

  public get(index: number): ColorRgbMutable {
    return this.comp[index]!;
  }

  public asArray(): ColorRgbMutable[] {
    return this.comp;
  }

  public Clear(flags?: number): void {
    const useFlags = flags ?? ScatteringComponent.SCATTERING_ALL;
    for (let i = 0; i < ScatteringComponent.SCATTERING_COMPONENTS; i++) {
      if ((useFlags & (1 << i)) !== 0) {
        this.comp[i]!.clear();
      }
    }
  }

  public Fill(col: ColorRgbMutable, flags?: number): void {
    const useFlags = flags ?? ScatteringComponent.SCATTERING_ALL;
    for (let i = 0; i < ScatteringComponent.SCATTERING_COMPONENTS; i++) {
      if ((useFlags & (1 << i)) !== 0) {
        this.comp[i]!.set(col.getRed(), col.getGreen(), col.getBlue());
      }
    }
  }

  public Sum(flags?: number): ColorRgbMutable {
    const useFlags = flags ?? ScatteringComponent.SCATTERING_ALL;
    const result = new ColorRgbMutable();
    result.clear();

    for (let i = 0; i < ScatteringComponent.SCATTERING_COMPONENTS; i++) {
      if ((useFlags & (1 << i)) !== 0) {
        result.add(result, this.comp[i]!);
      }
    }

    return result;
  }
}
