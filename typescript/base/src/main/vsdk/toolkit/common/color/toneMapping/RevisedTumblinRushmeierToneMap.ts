import { Math as JavaMath } from "../../../../../java/lang/Math.js";
import { ColorRgb } from "../ColorRgb.js";
import { ToneMap } from "./ToneMap.js";
import { ToneMappingContext } from "./ToneMappingContext.js";

/**
References:

[TUMB1999b] J. Tumblin, J.K. Hodgins, B.K. Guenter. Two Methods for Display of High
Contrast Images, ACM Transactions on Graphics, 18:1, 1999, pp. 56-94.
PDF: doc/references/[TUMB1999b]_*.pdf
Section 5, Equations (15) to (20): the revised Tumblin-Rushmeier operator
    L_d = m(L_wa) L_da (L_w / L_wa)^(gamma_w / gamma_d)               (17)
All luminances in cd/m^2.
*/
export class RevisedTumblinRushmeierToneMap extends ToneMap {
    private gammaRatio = 0.0;
    private comp = 0.0;
    private display = 0.0;
    private lwaRTR = 0.0;
    private ldaRTR = 0.0;

    public constructor() {
        super();
    }

    protected override initParameters(toneMapOptions: ToneMappingContext): void {
        // World adaptation L_wa, used again by every mapping in Equation (17)
        this.lwaRTR = toneMapOptions.realWorldAdaptionLuminance;
        const maximumDisplayLuminance = toneMapOptions.maximumDisplayLuminance;
        const maximumDisplayContrast = toneMapOptions.maximumDisplayContrast;

        // Display adaptation L_da = L_dmax / sqrt(C_max), as [TUMB1993](14)
        this.ldaRTR = maximumDisplayLuminance / JavaMath.sqrt(maximumDisplayContrast);

        // Equations [TUMB1999b](16) and (17): exponent gamma_w / gamma_d, with
        // gamma_w = gamma(L_wa) and gamma_d = gamma(L_da) from Equation (18)
        this.gammaRatio =
            RevisedTumblinRushmeierToneMap.stevensGamma(this.lwaRTR) /
            RevisedTumblinRushmeierToneMap.stevensGamma(this.ldaRTR);

        // Equation [TUMB1999b](20): gamma_wd = gamma_w / (1.855 + 0.4 log(L_da)).
        // The paper does not print the base of this logarithm; base 10 is taken
        // as in Equation (18). The original RenderPark code used the natural
        // logarithm here.
        const gwd =
            RevisedTumblinRushmeierToneMap.stevensGamma(this.lwaRTR) / (1.855 + 0.4 * JavaMath.log10(this.ldaRTR));

        // Equation [TUMB1999b](19): m(L_wa) = sqrt(C_max)^(gamma_wd - 1),
        // stored premultiplied by L_da as the factor m(L_wa) L_da of Equation (17)
        this.comp = JavaMath.pow(JavaMath.sqrt(maximumDisplayContrast), gwd - 1) * this.ldaRTR;

        // Display input in [0, 1]: L_d / L_dmax
        this.display = this.comp / maximumDisplayLuminance;
    }

    /**
    Display luminance for the world luminance of "radiance", Equation
    [TUMB1999b](17), applied as a scale of the colour
    */
    public override scaleForComputations(radiance: ColorRgb): ColorRgb {
        const rwl = this.getColorSpace().spectrumLuminance(radiance.getR(), radiance.getG(), radiance.getB());
        let scale: number;

        if (rwl > 0.0) {
            // Equation [TUMB1999b](17) in multiplicative scale form
            scale = (this.comp * JavaMath.pow(rwl / this.lwaRTR, this.gammaRatio)) / rwl;
        } else {
            scale = 0.0;
        }

        return radiance.multiply(scale);
    }

    /**
    Display input L_d / L_dmax, Equation [TUMB1999b](17). As in
    TumblinRushmeierToneMap::scaleForDisplay, the world luminance is taken as
    pi times the luminance of "radiance", a factor that comes from the original
    RenderPark code and has no source in [TUMB1999b]
    */
    public override scaleForDisplay(radiance: ColorRgb): ColorRgb {
        const rwl =
            JavaMath.PI * this.getColorSpace().spectrumLuminance(radiance.getR(), radiance.getG(), radiance.getB());
        const efficacyInLumensPerWatt = this.getColorSpace().getEfficacyInLumensPerWatt();
        const photometric = radiance.multiply(efficacyInLumensPerWatt * JavaMath.PI);

        let scale: number;
        if (rwl > 0.0) {
            // Equation [TUMB1999b](17) in multiplicative scale form
            scale = (this.display * JavaMath.pow(rwl / this.lwaRTR, this.gammaRatio)) / rwl;
        } else {
            scale = 0.0;
        }

        return photometric.multiply(scale);
    }

    private static stevensGamma(lum: number): number {
        if (lum > 100.0) {
            return 2.655;
        } else {
            // Equation [TUMB1999b](18): gamma(L_a), at most 2.655 above 100 cd/m^2
            // and tending to zero at the threshold of vision
            return 1.855 + 0.4 * JavaMath.log10(lum + 2.3e-5);
        }
    }
}
