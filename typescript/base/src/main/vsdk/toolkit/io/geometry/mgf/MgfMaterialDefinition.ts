import { MgfMaterial } from "./MgfMaterial.js";

/**
A material the MGF reader gives a scene builder: the name of its material
context, the MGF material as the file wrote it (colors, spectra and
efficacies, roughnesses, complex index), and its sides as the reader applies
them (one-sided when the reader makes every surface one-sided). A builder
converts it into its own model, for instance with MgfMaterialConverter.
*/
export class MgfMaterialDefinition {
    private readonly name: string;
    private readonly material: MgfMaterial;
    private readonly sided: boolean;

    public constructor(inName: string, inMaterial: MgfMaterial, inSided: boolean) {
        this.name = inName;
        this.material = new MgfMaterial(inMaterial);
        this.sided = inSided;
    }

    public getName(): string {
        return this.name;
    }

    // Not to be changed: a copy of the material given
    public getMaterial(): MgfMaterial {
        return this.material;
    }

    public isSided(): boolean {
        return this.sided;
    }
}
