import { VSDK } from "../../../common/VSDK.js";
import { Cie } from "../../../common/color/Cie.js";
import { ColorRgb } from "../../../common/color/ColorRgb.js";
import { PhongLobe } from "../../../environment/material/PhongLobe.js";
import { PhongMaterial } from "../../../environment/material/PhongMaterial.js";
import { MgfColor } from "./MgfColor.js";
import type { MgfMaterialDefinition } from "./MgfMaterialDefinition.js";
import type { MgfWarningReporter } from "./MgfWarningReporter.js";

/**
Turns an MGF material into a VITRAL PhongMaterial: each component's (x, y)
and value become RGB in a color space (clipped to its gamut), the
reflectances and transmittances are scaled down when they add up to 1 or
more, the emittance goes from lumens to watts through the luminous efficacy
of its own color (the "ed" page), a roughness a becomes the Phong exponent
(0.6 / a)^2, and the index of refraction is kept for transmitting materials
only.
Two options change the conversion: the emittance through the color space's
white efficacy instead (RenderPark's conversion before 2026-12-09), and the
Phong exponent of the MGF application notes, off by default (owner decisions
D6 and D7 of rpkCpp doc/mgfPlan.md).
*/
export class MgfMaterialConverter {
    private colorSpace: Cie;
    private monochrome: boolean;
    private emittanceByColorEfficacy: boolean;
    private mgfNotesPhongExponent: boolean;
    private readonly epsilon: number;

    // RGB of the default Cie, in color
    public constructor() {
        this.colorSpace = new Cie();
        this.monochrome = false;
        this.emittanceByColorEfficacy = true;
        this.mgfNotesPhongExponent = false;
        this.epsilon = VSDK.EPSILON;
    }

    /** RGB color space MGF colors (CIE xy) are converted into */
    public getColorSpace(): Cie {
        return this.colorSpace;
    }

    public setColorSpace(value: Cie): void {
        this.colorSpace = value;
    }

    /** Colors become greys of the same luminance */
    public isMonochrome(): boolean {
        return this.monochrome;
    }

    public setMonochrome(value: boolean): void {
        this.monochrome = value;
    }

    /** "ed" goes from lumens to watts with the efficacy of its own color
    (its spectrum), as the "ed" page says (the default); false uses the
    color space's white efficacy (Cie.WHITE_EFFICACY_LUMENS_PER_WATT by
    default) instead */
    public isEmittanceByColorEfficacy(): boolean {
        return this.emittanceByColorEfficacy;
    }

    public setEmittanceByColorEfficacy(value: boolean): void {
        this.emittanceByColorEfficacy = value;
    }

    /** A roughness a gives the Phong exponent 2 / a^2, the conversion of the
    MGF application notes ("Converting between Phong specular power and
    Gaussian roughness"), instead of (0.6 / a)^2 */
    public isMgfNotesPhongExponent(): boolean {
        return this.mgfNotesPhongExponent;
    }

    public setMgfNotesPhongExponent(value: boolean): void {
        this.mgfNotesPhongExponent = value;
    }

    private static warn(warnings: MgfWarningReporter | null, message: string): void {
        if (warnings !== null) {
            warnings.warning(message);
        }
    }

    /**
    Returns true if the color was desaturated during clipping against the
    monitor gamut
    */
    private static clipGamut(rgb: number[]): boolean {
        // Really SHOULD desaturate instead of just clipping!
        let desaturated = false;
        for (let i = 0; i < 3; i++) {
            if (rgb[i]! < 0.0) {
                rgb[i] = 0.0;
                desaturated = true;
            }
        }
        return desaturated;
    }

    /**
    The largest of the RGB samples. Every wavelength of the visible spectrum
    should be checked; as a first approximation only the three primaries are
    */
    private static colorMax(color: ColorRgb): number {
        const samples = [color.getR(), color.getG(), color.getB()];
        let mx = -Number.MAX_VALUE;
        for (let i = 0; i < 3; i++) {
            if (samples[i]! > mx) {
                mx = samples[i]!;
            }
        }
        return mx;
    }

    /**
    Specular power = (0.6 / roughness)^2, or 2 / roughness^2 with the MGF
    notes' conversion; 0 for a smooth surface
    */
    private phongExponent(roughness: number): number {
        if (roughness === 0.0) {
            return 0.0;
        }
        if (this.mgfNotesPhongExponent) {
            return 2.0 / (roughness * roughness);
        }
        const n = 0.6 / roughness;
        return n * n;
    }

    /**
    Lumens per watt of an emittance of the given color
    */
    private edEfficacyInLumensPerWatt(color: MgfColor, warnings: MgfWarningReporter | null): number {
        if (!this.emittanceByColorEfficacy) {
            return this.colorSpace.getEfficacyInLumensPerWatt();
        }
        const efficacyInLumensPerWatt = color.withRepresentation(MgfColor.EFFICACY_IS_SET).getEfficacyInLumensPerWatt();
        if (efficacyInLumensPerWatt <= this.epsilon) {
            MgfMaterialConverter.warn(
                warnings,
                "emittance color without luminous efficacy ... using the color space's",
            );
            return this.colorSpace.getEfficacyInLumensPerWatt();
        }
        return efficacyInLumensPerWatt;
    }

    /**
    The RGB of an MGF color of the given value
    */
    private convertColor(color: MgfColor, intensity: number, warnings: MgfWarningReporter | null): ColorRgb {
        const xyz = [0.0, 0.0, 0.0];
        const rgb = [0.0, 0.0, 0.0];
        const xy = color.withRepresentation(MgfColor.XY_IS_SET);
        if (xy.getChromaticityY() > this.epsilon) {
            xyz[0] = (xy.getChromaticityX() / xy.getChromaticityY()) * intensity;
            xyz[1] = 1.0 * intensity;
            xyz[2] = ((1.0 - xy.getChromaticityX() - xy.getChromaticityY()) / xy.getChromaticityY()) * intensity;
        } else {
            MgfMaterialConverter.warn(warnings, "invalid color specification (Y<=0) ... setting to black");
            xyz[0] = 0.0;
            xyz[1] = 0.0;
            xyz[2] = 0.0;
        }
        if (xyz[0]! < 0.0 || xyz[1]! < 0.0 || xyz[2]! < 0.0) {
            MgfMaterialConverter.warn(
                warnings,
                "invalid color specification (negative CIE XYZ components) ... clipping to zero",
            );
            for (let i = 0; i < 3; i++) {
                if (xyz[i]! < 0.0) {
                    xyz[i] = 0.0;
                }
            }
        }
        this.colorSpace.transformColorFromXYZ2RGB(xyz, rgb);
        if (MgfMaterialConverter.clipGamut(rgb)) {
            MgfMaterialConverter.warn(warnings, "color desaturated during gamut clipping");
        }
        return new ColorRgb(rgb[0]!, rgb[1]!, rgb[2]!);
    }

    private grayOf(color: ColorRgb): ColorRgb {
        const gray = this.colorSpace.spectrumGray(color.getR(), color.getG(), color.getB());
        return new ColorRgb(gray, gray, gray);
    }

    // The new material is the caller's. warnings may be null
    public convert(definition: MgfMaterialDefinition, warnings: MgfWarningReporter | null): PhongMaterial {
        const material = definition.getMaterial();
        // Intensities and chromaticities to RGB: "ed" is in lumens / m^2, the
        // reflectances and transmittances have no units
        const edInLumensPerSquareMeter = this.convertColor(
            material.getDiffuseEmission().getColor(),
            material.getDiffuseEmission().getValue(),
            warnings,
        );
        let Rd = this.convertColor(
            material.getDiffuseReflection().getColor(),
            material.getDiffuseReflection().getValue(),
            warnings,
        );
        let Td = this.convertColor(
            material.getDiffuseTransmission().getColor(),
            material.getDiffuseTransmission().getValue(),
            warnings,
        );
        let Rs = this.convertColor(
            material.getSpecularReflection().getColor(),
            material.getSpecularReflection().getValue(),
            warnings,
        );
        let Ts = this.convertColor(
            material.getSpecularTransmission().getColor(),
            material.getSpecularTransmission().getValue(),
            warnings,
        );

        // Check/correct range of reflectances and transmittances
        let a = MgfMaterialConverter.colorMax(Rd.add(Rs));
        if (a > 1.0 - this.epsilon) {
            MgfMaterialConverter.warn(warnings, "invalid material specification: total reflectance shall be < 1");
            a = (1.0 - this.epsilon) / a;
            Rd = Rd.multiply(a);
            Rs = Rs.multiply(a);
        }
        a = MgfMaterialConverter.colorMax(Td.add(Ts));
        if (a > 1.0 - this.epsilon) {
            MgfMaterialConverter.warn(warnings, "invalid material specification: total transmittance shall be < 1");
            a = (1.0 - this.epsilon) / a;
            Td = Td.multiply(a);
            Ts = Ts.multiply(a);
        }

        // Convert lumen / m^2 to W / m^2
        let edInWattsPerSquareMeter = edInLumensPerSquareMeter.multiply(
            1.0 / this.edEfficacyInLumensPerWatt(material.getDiffuseEmission().getColor(), warnings),
        );
        let esInWattsPerSquareMeter = new ColorRgb(0.0, 0.0, 0.0);

        if (this.monochrome) {
            edInWattsPerSquareMeter = this.grayOf(edInWattsPerSquareMeter);
            esInWattsPerSquareMeter = this.grayOf(esInWattsPerSquareMeter);
            Rd = this.grayOf(Rd);
            Rs = this.grayOf(Rs);
            Td = this.grayOf(Td);
            Ts = this.grayOf(Ts);
        }

        let emission: PhongLobe | null = null;
        if (!edInWattsPerSquareMeter.isBlack() || !esInWattsPerSquareMeter.isBlack()) {
            emission = new PhongLobe(edInWattsPerSquareMeter, esInWattsPerSquareMeter, 0.0);
        }
        let reflection: PhongLobe | null = null;
        if (!Rd.isBlack() || !Rs.isBlack()) {
            reflection = new PhongLobe(Rd, Rs, this.phongExponent(material.getSpecularReflection().getRoughness()));
        }
        let transmission: PhongLobe | null = null;
        let refractionIndexReal = 1.0;
        let refractionIndexImaginary = 0.0;
        if (!Td.isBlack() || !Ts.isBlack()) {
            transmission = new PhongLobe(Td, Ts, this.phongExponent(material.getSpecularTransmission().getRoughness()));
            refractionIndexReal = material.getRefractionIndexReal();
            refractionIndexImaginary = material.getRefractionIndexImaginary();
        }
        return new PhongMaterial(
            definition.getName(),
            reflection,
            transmission,
            emission,
            null,
            definition.isSided(),
            refractionIndexReal,
            refractionIndexImaginary,
        );
    }
}
