import { MgfMaterialComponent } from "./MgfMaterialComponent.js";

/**
An MGF material as the file gives it: its five components, its complex
index of refraction ("ir") and its sides ("sides")
*/
export class MgfMaterial {
    private sided: boolean; // true if one-sided, false if two-sided
    private refractionIndexReal: number;
    private refractionIndexImaginary: number;
    // Components do not change: a material shares them with its copies
    private diffuseReflection: MgfMaterialComponent;
    private diffuseTransmission: MgfMaterialComponent;
    private diffuseEmission: MgfMaterialComponent;
    private specularReflection: MgfMaterialComponent;
    private specularTransmission: MgfMaterialComponent;

    /** The default MGF material (a two-sided black absorber with index 1),
    or a copy of another */
    public constructor();
    public constructor(other: MgfMaterial);
    public constructor(other?: MgfMaterial) {
        if (other === undefined) {
            this.sided = false;
            this.refractionIndexReal = 1.0;
            this.refractionIndexImaginary = 0.0;
            this.diffuseReflection = new MgfMaterialComponent();
            this.diffuseTransmission = new MgfMaterialComponent();
            this.diffuseEmission = new MgfMaterialComponent();
            this.specularReflection = new MgfMaterialComponent();
            this.specularTransmission = new MgfMaterialComponent();
        } else {
            this.sided = other.sided;
            this.refractionIndexReal = other.refractionIndexReal;
            this.refractionIndexImaginary = other.refractionIndexImaginary;
            this.diffuseReflection = other.diffuseReflection;
            this.diffuseTransmission = other.diffuseTransmission;
            this.diffuseEmission = other.diffuseEmission;
            this.specularReflection = other.specularReflection;
            this.specularTransmission = other.specularTransmission;
        }
    }

    public isSided(): boolean {
        return this.sided;
    }

    public setSided(value: boolean): void {
        this.sided = value;
    }

    public getRefractionIndexReal(): number {
        return this.refractionIndexReal;
    }

    public getRefractionIndexImaginary(): number {
        return this.refractionIndexImaginary;
    }

    public setRefractionIndex(real: number, imaginary: number): void {
        this.refractionIndexReal = real;
        this.refractionIndexImaginary = imaginary;
    }

    public getDiffuseReflection(): MgfMaterialComponent {
        return this.diffuseReflection;
    }

    public setDiffuseReflection(value: MgfMaterialComponent): void {
        this.diffuseReflection = value;
    }

    public getDiffuseTransmission(): MgfMaterialComponent {
        return this.diffuseTransmission;
    }

    public setDiffuseTransmission(value: MgfMaterialComponent): void {
        this.diffuseTransmission = value;
    }

    public getDiffuseEmission(): MgfMaterialComponent {
        return this.diffuseEmission;
    }

    public setDiffuseEmission(value: MgfMaterialComponent): void {
        this.diffuseEmission = value;
    }

    public getSpecularReflection(): MgfMaterialComponent {
        return this.specularReflection;
    }

    public setSpecularReflection(value: MgfMaterialComponent): void {
        this.specularReflection = value;
    }

    public getSpecularTransmission(): MgfMaterialComponent {
        return this.specularTransmission;
    }

    public setSpecularTransmission(value: MgfMaterialComponent): void {
        this.specularTransmission = value;
    }
}
