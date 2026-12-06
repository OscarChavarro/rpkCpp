import type { ColorRgbMutable } from "../../common/color/ColorRgbMutable";

/**
A Phong lobe as the MGF reader converts it: diffuse and specular colors in
the RGB color space of the reader, and the specular exponent. The VITRAL
TypeScript subset has no PhongLobe yet; this takes its place until the
TypeScript port moves to the VITRAL material model of the C++ port.
*/
export class MgfMaterialLobe {
  public constructor(
    private readonly diffuse: ColorRgbMutable,
    private readonly specular: ColorRgbMutable,
    private readonly exponent: number,
  ) {
  }

  public getDiffuse(): ColorRgbMutable {
    return this.diffuse;
  }

  public getSpecular(): ColorRgbMutable {
    return this.specular;
  }

  public getExponent(): number {
    return this.exponent;
  }
}
