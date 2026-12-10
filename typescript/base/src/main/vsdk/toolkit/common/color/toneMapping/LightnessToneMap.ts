import { Math as JavaMath } from "../../../../../java/lang/Math.js";
import { Logger } from "../../logging/Logger.js";
import { ColorRgb } from "../ColorRgb.js";
import { ToneMap } from "./ToneMap.js";
import { ToneMappingContext } from "./ToneMappingContext.js";

/**
References:

[CIE1976] CIE 1976 L*a*b* colour space, as given in CIE 15 Colorimetry and in
G. Wyszecki, W.S. Stiles. Color Science: Concepts and Methods, Quantitative
Data and Formulae, 2nd ed., Wiley, 1982.
The CIE 1976 lightness of a luminance Y against the reference white Y_n is
    L* = 116 (Y / Y_n)^(1/3) - 16    if Y / Y_n > 0.008856
    L* = 903.3 Y / Y_n               otherwise

No tone mapping publication is known for this operator: it comes from the
original RenderPark code and applies L* / 100 as the display value of the
largest colour channel, the reference white being the reference luminance of
the tone mapping context. That luminance is estimated when the scene is built
as 5.42 times the luminance of a white Lambertian surface under the average
direct irradiance of the scene; 5.42 is close to 1 / 0.1842, the relative
luminance of L* = 50, so such a surface maps to mid gray (L* = 50).
*/
export class LightnessToneMap extends ToneMap {
    // The context of init: its reference luminance is read when tone mapping,
    // since the scene builder estimates it after the operator is chosen
    private context: ToneMappingContext | null = null;

    public constructor() {
        super();
    }

    protected override initParameters(toneMapOptions: ToneMappingContext): void {
        this.context = toneMapOptions;
    }

    /**
    Not available: the original RenderPark code has no world to display
    luminance mapping for this operator either
    */
    public override scaleForComputations(radiance: ColorRgb): ColorRgb {
        Logger.reportMessage(
            this,
            Logger.WARNING,
            "ScaleForComputations",
            "LightnessToneMap.ts 43 not yet implemented",
        );
        return radiance;
    }

    /**
    Scales the colour so that its largest channel becomes its lightness L* / 100,
    which keeps the chromaticity
    */
    public override scaleForDisplay(radiance: ColorRgb): ColorRgb {
        const r = radiance.getR();
        const g = radiance.getG();
        const b = radiance.getB();
        const max = r > g ? (r > b ? r : b) : g > b ? g : b;
        if (max < 1e-32) {
            return radiance;
        }

        // Multiply by WHITE EFFICACY to convert W/m^2sr to nits
        // (reference luminance is also in nits)
        const scaleFactor = this.lightness(this.getColorSpace().getEfficacyInLumensPerWatt() * max);
        if (scaleFactor === 0.0) {
            return radiance;
        }

        return radiance.multiply(scaleFactor / max);
    }

    private lightness(luminance: number): number {
        if (this.context === null || this.context.referenceLuminance === 0.0) {
            return 0.0;
        }

        // [CIE1976] L* / 100 of Y / Y_n. The exponent is 0.33 instead of 1/3, as
        // in the original RenderPark code
        const relativeLuminance = luminance / this.context.referenceLuminance;
        if (relativeLuminance > 0.008856) {
            return 1.16 * JavaMath.pow(relativeLuminance, 0.33) - 0.16;
        } else {
            return 9.033 * relativeLuminance;
        }
    }
}
