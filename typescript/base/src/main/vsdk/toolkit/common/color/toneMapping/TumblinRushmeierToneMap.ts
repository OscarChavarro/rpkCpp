import { Math as JavaMath } from "../../../../../java/lang/Math.js";
import { ColorRgb } from "../ColorRgb.js";
import { ToneMap } from "./ToneMap.js";
import { ToneMappingContext } from "./ToneMappingContext.js";

/**
References:

[TUMB1993] J. Tumblin, H.E. Rushmeier. Tone Reproduction for Realistic Images,
IEEE Computer Graphics and Applications, 13:6, 1993, pp. 42-48.
PDF: doc/references/[TUMB1993]_*.pdf

[COHE1993] M.F. Cohen, J.R. Wallace. Radiosity and Realistic Image Synthesis,
Academic Press, 1993, section 9.5 retells this operator. Its Equation
(9.16) prints the alpha slope as 0.41: an erratum, the primary source
[TUMB1993](9) gives 0.4, which is used here.
PDF: doc/references/[COHE1993]_*.pdf

The observer model of [TUMB1993] works in lamberts (Stevens' data, Equation
(8a)), hence the tmoCandelaLambert conversions. The display gamma 1/gamma_d
of Equation (15) is not applied here, but by the gamma tables of the
tone mapping context.
*/
export class TumblinRushmeierToneMap extends ToneMap {
    private invCMaximum = 0.0;
    private lrwmComp = 0.0;
    private lrwmDisplay = 0.0;
    private lrwExponent = 0.0;
    private lda = 0.0;

    public constructor() {
        super();
    }

    protected override initParameters(toneMapOptions: ToneMappingContext): void {
        const lwa = toneMapOptions.realWorldAdaptionLuminance;
        const maximumDisplayLuminance = toneMapOptions.maximumDisplayLuminance;
        const maximumDisplayContrast = toneMapOptions.maximumDisplayContrast;
        // Equation [TUMB1993](14): display adaptation L_w(d) = L_dmax / sqrt(C_max),
        // the midpoint of the display range on a logarithmic scale
        this.lda = maximumDisplayLuminance / JavaMath.sqrt(maximumDisplayContrast);

        // Equations [TUMB1993](9) and (10), real-world observer (L_w in lamberts):
        //     alpha(L_w) = 0.4 log10(L_w) + 2.92
        //     beta(L_w) = -0.4 (log10(L_w))^2 - 2.584 log10(L_w) + 2.0208
        let l10 = JavaMath.log10(ToneMap.tmoCandelaLambert(lwa));
        const alpha = 0.4 * l10 + 2.92;
        const beta = -0.4 * (l10 * l10) - 2.584 * l10 + 2.0208;

        // Equations [TUMB1993](9) and (10), display observer at L_w(d)
        l10 = JavaMath.log10(ToneMap.tmoCandelaLambert(this.lda));
        const alphaD = 0.4 * l10 + 2.92;
        const betaD = -0.4 * (l10 * l10) - 2.584 * l10 + 2.0208;

        // Equation [TUMB1993](13), observers connected back to back (B_rw = B_d):
        //     L_d = L_rw^(alpha_rw / alpha_d) 10^((beta_rw - beta_d) / alpha_d)
        // and Equation (15) divides by L_dmax and subtracts 1 / C_max
        this.lrwExponent = alpha / alphaD;
        this.lrwmComp = JavaMath.pow(10.0, (beta - betaD) / alphaD);
        this.lrwmDisplay = this.lrwmComp / ToneMap.tmoCandelaLambert(maximumDisplayLuminance);
        this.invCMaximum = 1.0 / maximumDisplayContrast;
    }

    /**
    Display luminance for the world luminance of "radiance", Equation
    [TUMB1993](13), with the lambert conversion around it (cd/m^2 in and out)
    */
    public override scaleForComputations(radiance: ColorRgb): ColorRgb {
        const rwl = this.getColorSpace().spectrumLuminance(radiance.getR(), radiance.getG(), radiance.getB());

        let scale: number;
        if (rwl > 0.0) {
            const m = ToneMap.tmoLambertCandela(
                JavaMath.pow(ToneMap.tmoCandelaLambert(rwl), this.lrwExponent) * this.lrwmComp,
            );
            scale = m > 0.0 ? m / rwl : 0.0;
        } else {
            scale = 0.0;
        }

        return radiance.multiply(scale);
    }

    /**
    Display input n before gamma, Equation [TUMB1993](15):
        n^gamma_d = L_rw^(alpha_rw / alpha_d) 10^((beta_rw - beta_d) / alpha_d) / L_dmax - 1 / C_max
    The world luminance L_rw is taken as pi times the luminance of "radiance":
    the factor pi comes from the original RenderPark code and has no source in
    [TUMB1993], which uses the luminance itself; scaleForComputations has no
    such factor
    */
    public override scaleForDisplay(radiance: ColorRgb): ColorRgb {
        const rwl =
            JavaMath.PI * this.getColorSpace().spectrumLuminance(radiance.getR(), radiance.getG(), radiance.getB());
        const efficacyInLumensPerWatt = this.getColorSpace().getEfficacyInLumensPerWatt();
        const photometric = radiance.multiply(efficacyInLumensPerWatt * JavaMath.PI);

        let scale: number;
        if (rwl > 0.0) {
            const m =
                JavaMath.pow(ToneMap.tmoCandelaLambert(rwl), this.lrwExponent) * this.lrwmDisplay - this.invCMaximum;
            scale = m > 0.0 ? m / rwl : 0.0;
        } else {
            scale = 0.0;
        }

        return photometric.multiply(scale);
    }
}
