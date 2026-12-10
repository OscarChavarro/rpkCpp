import { Math as JavaMath } from "../../../../../java/lang/Math.js";
import { ColorRgb } from "../ColorRgb.js";
import { ToneMap } from "./ToneMap.js";
import { ToneMappingContext } from "./ToneMappingContext.js";

/**
References:

[FERW1996] J.A. Ferwerda, S.N. Pattanaik, P. Shirley, D. Greenberg. A Model of
Visual Adaptation for Realistic Image Synthesis, SIGGRAPH 1996,
pp. 249-258. Section 4, Equations (1) to (6).
PDF: doc/references/[FERW1996]_*.pdf

[WARD1994] G. Ward. A Contrast-Based Scalefactor for Luminance Display,
Graphics Gems IV, chapter VII.2, Academic Press, 1994, pp. 415-421: the
visibility matching that [FERW1996] extends with a rod system.
PDF: doc/references/GraphicsGems4.pdf

This is a partial implementation of [FERW1996], as the original RenderPark
code named it ("Partial Ferwerda's Mapping"): it has the photopic and
scotopic threshold matching and the mesopic blend of section 4, but neither
the acuity filter of section 4.1 nor the time course of sections 4.2 and 4.3.

Differences with the paper, kept from the original RenderPark code:
- The scotopic world adaptation luminance is taken equal to the photopic one
  (L_wa, from the tone mapping context): the scene has no scotopic luminance
  estimate. [FERW1996] section 4.4 takes half the highest visible luminance.
- The weights of the scotopic luminance of a display RGB colour (0.062,
  0.608, 0.330) have no source in [FERW1996].
- k(L_a) of Equation (6) goes linearly in log10(L_wa) from 1 at -2.5 to 0 at
  0.8. The paper only says that k goes from 1 to 0 across the mesopic range.
*/
export class FerwerdaToneMap extends ToneMap {
    private readonly scotopicWeights: ColorRgb;
    private msf = 0.0;
    private pmComp = 0.0;
    private pmDisplay = 0.0;
    private smComp = 0.0;
    private smDisplay = 0.0;
    private lda = 0.0;

    public constructor() {
        super();
        this.scotopicWeights = new ColorRgb(0.062, 0.608, 0.33);
    }

    protected override initParameters(toneMapOptions: ToneMappingContext): void {
        const realWorldAdaptionLuminance = toneMapOptions.realWorldAdaptionLuminance;
        const maximumDisplayLuminance = toneMapOptions.maximumDisplayLuminance;
        const logLwa = JavaMath.log10(realWorldAdaptionLuminance);

        // [FERW1996] section 4.4: the display observer adapts to half the
        // maximum screen luminance
        this.lda = maximumDisplayLuminance / 2.0;
        const logLda = JavaMath.log10(this.lda);

        // k(L_a) of Equation [FERW1996](6)
        this.msf = FerwerdaToneMap.mesopicScaleFactor(logLwa);

        // Equation [FERW1996](3), m = t(L_da) / t(L_wa), for the cones: the cone
        // t.v.i. t_p of Equation (4) for both observers
        this.pmComp = FerwerdaToneMap.photopicOperator(logLda) / FerwerdaToneMap.photopicOperator(logLwa);

        // Equation [FERW1996](3) for the rods: the rod t.v.i. t_s of Equation (5)
        // for the world observer and the cone t.v.i. t_p of Equation (4) for the
        // display observer, "because the display observer is in a photopic state
        // of adaptation" (section 4). The original RenderPark code used t_s for
        // the display observer too.
        this.smComp = FerwerdaToneMap.photopicOperator(logLda) / FerwerdaToneMap.scotopicOperator(logLwa);

        // Display input in [0, 1]: L_d / L_dmax
        this.pmDisplay = this.pmComp / maximumDisplayLuminance;
        this.smDisplay = this.smComp / maximumDisplayLuminance;
    }

    /**
    Equation [FERW1996](6), L_d = L_dp + k(L_a) L_ds: the photopic mapping
    L_dp = m_p L_w of each colour channel (Equation (1)), plus the achromatic
    scotopic mapping L_ds = m_s L_ws added to every channel, where L_ws is the
    scotopic luminance of the colour. "photopicScale" and "scotopicScale" are
    the multipliers m_p and m_s, with or without the division by L_dmax
    */
    private map(radiance: ColorRgb, photopicScale: number, scotopicScale: number): ColorRgb {
        // Photometric values (cd/m^2) of the radiance (W/sr/m^2)
        const p = radiance.multiply(this.getColorSpace().getEfficacyInLumensPerWatt());

        // k(L_a) L_ds: the scotopic grayscale shift
        const sl =
            scotopicScale *
            this.msf *
            (p.getR() * this.scotopicWeights.getR() +
                p.getG() * this.scotopicWeights.getG() +
                p.getB() * this.scotopicWeights.getB());

        // L_dp: the photopic luminance
        const photopic = p.multiply(photopicScale);

        if (sl > 0.0) {
            return new ColorRgb(photopic.getR() + sl, photopic.getG() + sl, photopic.getB() + sl);
        }
        return photopic;
    }

    /**
    Display luminance (cd/m^2), Equation [FERW1996](6)
    */
    public override scaleForComputations(radiance: ColorRgb): ColorRgb {
        return this.map(radiance, this.pmComp, this.smComp);
    }

    /**
    Display input L_d / L_dmax, Equation [FERW1996](6)
    */
    public override scaleForDisplay(radiance: ColorRgb): ColorRgb {
        return this.map(radiance, this.pmDisplay, this.smDisplay);
    }

    /**
    Equation [FERW1996](4): cone threshold versus intensity t_p(L_a), a fit of
    the photopic data of Figure 3. Returns t_p, the argument is log10(L_a)
    */
    private static photopicOperator(logLa: number): number {
        let r: number;
        if (logLa <= -2.6) {
            r = -0.72;
        } else if (logLa >= 1.9) {
            r = logLa - 1.255;
        } else {
            r = JavaMath.pow(0.249 * logLa + 0.65, 2.7) - 0.72;
        }

        return JavaMath.pow(10.0, r);
    }

    /**
    Equation [FERW1996](5): rod threshold versus intensity t_s(L_a), a fit of
    the scotopic data of Figure 3. Returns t_s, the argument is log10(L_a)
    */
    private static scotopicOperator(logLa: number): number {
        let r: number;
        if (logLa <= -3.94) {
            r = -2.86;
        } else if (logLa >= -1.44) {
            r = logLa - 0.395;
        } else {
            r = JavaMath.pow(0.405 * logLa + 1.6, 2.18) - 2.86;
        }

        return JavaMath.pow(10.0, r);
    }

    /**
    k(L_a) of Equation [FERW1996](6): 1 below the mesopic range, 0 above it and
    linear in log10(L_wa) in between. The bounds -2.5 and 0.8 come from the
    original RenderPark code
    */
    private static mesopicScaleFactor(logLwa: number): number {
        if (logLwa < -2.5) {
            return 1.0;
        } else if (logLwa > 0.8) {
            return 0.0;
        } else {
            return (0.8 - logLwa) / 3.3;
        }
    }
}
