import type { MgfMaterialLobe } from "./MgfMaterialLobe";

/**
A material as the MGF reader converts it: emission, reflection and
transmission lobes (null for an absent one) in the RGB color space of the
reader, the refraction index of the transmission and whether the material is
two-sided (false) or one-sided (true). The definition is not changed after
its creation; a scene builder may keep its lobes.
*/
export class MgfMaterialDefinition {
  // Adopts the lobes
  public constructor(
    private readonly name: string,
    private readonly emission: MgfMaterialLobe | null,
    private readonly reflection: MgfMaterialLobe | null,
    private readonly transmission: MgfMaterialLobe | null,
    private readonly refractionIndexReal: number,
    private readonly refractionIndexImaginary: number,
    private readonly sided: boolean,
  ) {
  }

  public getName(): string {
    return this.name;
  }

  public getEmission(): MgfMaterialLobe | null {
    return this.emission;
  }

  public getReflection(): MgfMaterialLobe | null {
    return this.reflection;
  }

  public getTransmission(): MgfMaterialLobe | null {
    return this.transmission;
  }

  public getRefractionIndexReal(): number {
    return this.refractionIndexReal;
  }

  public getRefractionIndexImaginary(): number {
    return this.refractionIndexImaginary;
  }

  public isSided(): boolean {
    return this.sided;
  }
}
