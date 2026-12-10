import { Math as JavaMath } from "../../../../../java/lang/Math.js";
import { ColorRgb } from "../ColorRgb.js";
import { ToneMap } from "./ToneMap.js";
import { ToneMappingContext } from "./ToneMappingContext.js";

/**
References:

[WARD1994] G. Ward. A Contrast-Based Scalefactor for Luminance Display,
Graphics Gems IV, chapter VII.2, Academic Press, 1994, pp. 415-421.
PDF: doc/references/GraphicsGems4.pdf
This Gem is the primary publication of the operator; its equations are
not numbered, so they are cited by section and page. Its visibility
model is Blackwell's threshold data as published by the CIE:

[CIE1981] An Analytic Model for Describing the Influence of Lighting
Parameters upon Visual Performance, vol. 1: Technical Foundations,
CIE 19/2.1, Technical Committee 3.1, 1981.

[FERW1996] (Equations (1) to (3)) restates the same operator in the
threshold-versus-intensity form t(L_da) = m t(L_wa).
*/
export class WardToneMap extends ToneMap {
    private comp = 0.0;
    private display = 0.0;
    private lda = 0.0;

    public constructor() {
        super();
    }

    protected override initParameters(toneMapOptions: ToneMappingContext): void {
        const realWorldAdaptionLuminance = toneMapOptions.realWorldAdaptionLuminance;
        const maximumDisplayLuminance = toneMapOptions.maximumDisplayLuminance;

        // [WARD1994] section "Derivation", p. 418: nominal viewing conditions,
        // display adaptation L_da = L_dmax / 2
        this.lda = maximumDisplayLuminance / 2.0;

        // [WARD1994] p. 417: Blackwell's just noticeable difference [CIE1981]
        //     dL(L_a) = 0.0594 (1.219 + L_a^0.4)^2.5   (L_a in cd/m^2)
        // and dL(L_da) = m dL(L_wa) give, p. 418, the multiplier
        //     m = [(1.219 + L_da^0.4) / (1.219 + L_wa^0.4)]^2.5
        // from world luminance to display luminance, L_d = m L_w
        const p1 = JavaMath.pow(this.lda, 0.4);
        const p2 = JavaMath.pow(realWorldAdaptionLuminance, 0.4);
        const p3 = (1.219 + p1) / (1.219 + p2);
        this.comp = JavaMath.pow(p3, 2.5);

        // [WARD1994] p. 418: scalefactor to display input in [0, 1]
        //     sf = (1 / L_dmax) [(1.219 + (L_dmax / 2)^0.4) / (1.219 + L_wa^0.4)]^2.5
        this.display = this.comp / maximumDisplayLuminance;
    }

    /**
    World to display mapping L_d = m L_w, [WARD1994] p. 418. The multiplier
    m is dimensionless, so the result keeps the units of "radiance"
    */
    public override scaleForComputations(radiance: ColorRgb): ColorRgb {
        return radiance.multiply(this.comp);
    }

    /**
    Display input = sf L_w, [WARD1994] p. 418. The luminous efficacy turns the
    radiance (W/sr/m^2) into luminance (cd/m^2). The scalefactor applies to each
    channel, so it keeps colour and image contrast (p. 419, "Conclusion")
    */
    public override scaleForDisplay(radiance: ColorRgb): ColorRgb {
        const efficacyInLumensPerWatt = this.getColorSpace().getEfficacyInLumensPerWatt();

        return radiance.multiply(efficacyInLumensPerWatt * this.display);
    }
}
