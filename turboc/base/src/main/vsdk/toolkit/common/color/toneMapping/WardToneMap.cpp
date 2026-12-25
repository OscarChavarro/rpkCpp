#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/Math.h"
#include "vsdk/toolkit/common/color/toneMapping/WardToneMap.h"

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

// C++ port note: the scalars are zeroed explicitly (the value initialization
// of the cpp port)
WardToneMap::WardToneMap(): comp(0.0), display(0.0), lda(0.0) {
}

WardToneMap::~WardToneMap() {
}

void
WardToneMap::initParameters(const ToneMappingContext &toneMapOptions) {
    const double realWorldAdaptionLuminance = toneMapOptions.getRealWorldAdaptionLuminance();
    const double maximumDisplayLuminance = toneMapOptions.getMaximumDisplayLuminance();

    // [WARD1994] section "Derivation", p. 418: nominal viewing conditions,
    // display adaptation L_da = L_dmax / 2
    lda = maximumDisplayLuminance / 2.0;

    // [WARD1994] p. 417: Blackwell's just noticeable difference [CIE1981]
    //     dL(L_a) = 0.0594 (1.219 + L_a^0.4)^2.5   (L_a in cd/m^2)
    // and dL(L_da) = m dL(L_wa) give, p. 418, the multiplier
    //     m = [(1.219 + L_da^0.4) / (1.219 + L_wa^0.4)]^2.5
    // from world luminance to display luminance, L_d = m L_w
    const double p1 = Math::pow(lda, 0.4);
    const double p2 = Math::pow(realWorldAdaptionLuminance, 0.4);
    const double p3 = (1.219 + p1) / (1.219 + p2);
    comp = Math::pow(p3, 2.5);

    // [WARD1994] p. 418: scalefactor to display input in [0, 1]
    //     sf = (1 / L_dmax) [(1.219 + (L_dmax / 2)^0.4) / (1.219 + L_wa^0.4)]^2.5
    display = comp / maximumDisplayLuminance;
}

/**
World to display mapping L_d = m L_w, [WARD1994] p. 418. The multiplier
m is dimensionless, so the result keeps the units of "radiance"
*/
ColorRgb
WardToneMap::scaleForComputations(const ColorRgb &radiance) const {
    return radiance.multiply(comp);
}

/**
Display input = sf L_w, [WARD1994] p. 418. The luminous efficacy turns the
radiance (W/sr/m^2) into luminance (cd/m^2). The scalefactor applies to each
channel, so it keeps colour and image contrast (p. 419, "Conclusion")
*/
ColorRgb
WardToneMap::scaleForDisplay(const ColorRgb &radiance) const {
    const double efficacyInLumensPerWatt = getColorSpace().getEfficacyInLumensPerWatt();

    return radiance.multiply(efficacyInLumensPerWatt * display);
}
