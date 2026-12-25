#include "java/lang/Math.h"
#include "vsdk/toolkit/common/color/Cie.h"
#include "vsdk/toolkit/common/color/toneMapping/ToneMap.h"
#include "app/options/ToneMapOptions.h"

const CommandLineChoice ToneMapOptions::TONE_MAPS[] = {
    CommandLineChoice("lightness", 0, "Lightness mapping"),
    CommandLineChoice("tumblin-rushmeier", 1, "Tumblin and Rushmeier's mapping"),
    CommandLineChoice("ward", 2, "Ward's mapping"),
    CommandLineChoice("revised-tumblin-rushmeier", 3, "Revised Tumblin and Rushmeier's mapping"),
    CommandLineChoice("ferwerda", 4, "Ferwerda's mapping (partial)")
};

const char *const ToneMapOptions::TONE_MAP_CLASS_NAMES[] = {
    "Lightness", "TumblinRushmeier", "Ward", "RevisedTR", "Ferwerda"
};

const CommandLineChoice ToneMapOptions::ADAPTATIONS[] = {
    CommandLineChoice("none", TMA_NONE, "Keep --tone-map-world-adaptation-luminance"),
    CommandLineChoice("average", TMA_AVERAGE, "Average luminance of the scene"),
    CommandLineChoice("median", TMA_MEDIAN, "Median luminance of the scene")
};

ToneMapOptions::ToneMapOptions():
    CommandLineOptionGroup("tone-map", "Tone mapping options"),
    toneMap("tone-map", "METHOD", "Tone mapping method.", TONE_MAPS, TONE_MAP_COUNT, 0),
    brightness("tone-map-brightness", "F", "Brightness adjustment: the radiance is scaled by 2 to the F.", 0.0),
    adaptation("tone-map-adaptation", "METHOD", "Estimate of the world adaptation luminance.", ADAPTATIONS,
        ADAPTATION_COUNT, TMA_MEDIAN),
    worldAdaptationLuminance("tone-map-world-adaptation-luminance", "CD_M2",
        "World adaptation luminance, in cd/m^2.", 10.0),
    maximumDisplayLuminance("tone-map-max-display-luminance", "CD_M2", "Maximum luminance of the display, in "
        "cd/m^2.", 100.0),
    maximumDisplayContrast("tone-map-max-display-contrast", "F", "Maximum contrast of the display.", 50.0),
    gamma("tone-map-gamma", "GAMMA", "Gamma of the display, the same for the three channels.", 1.7),
    gammaRgb("tone-map-gamma-rgb", "R G B", "Gamma of the display for each channel, in place of "
        "--tone-map-gamma."),
    red("color-space-red", "X Y", "CIE xy chromaticity of the red primary of the display.", Vector2Dd(0.64, 0.33)),
    green("color-space-green", "X Y", "CIE xy chromaticity of the green primary of the display.",
        Vector2Dd(0.29, 0.6)),
    blue("color-space-blue", "X Y", "CIE xy chromaticity of the blue primary of the display.",
        Vector2Dd(0.15, 0.06)),
    white("color-space-white", "X Y", "CIE xy chromaticity of the white point of the display.",
        Vector2Dd(0.333333333333, 0.333333333333))
{
    addOption(toneMap);
    addOption(brightness);
    addOption(adaptation);
    addOption(worldAdaptationLuminance);
    addOption(maximumDisplayLuminance);
    addOption(maximumDisplayContrast);
    addOption(gamma);
    addOption(gammaRgb);
    addOption(red);
    addOption(green);
    addOption(blue);
    addOption(white);
}

const char *
ToneMapOptions::getToneMapName() const {
    return TONE_MAP_CLASS_NAMES[toneMap.getValue()];
}

void
ToneMapOptions::applyTo(ToneMappingContext &context, double epsilon) const {
    if ( brightness.isGiven() ) {
        context.setBrightnessAdjust(brightness.getValue());
        context.setPowBrightnessAdjust(Math::pow(2.0, context.getBrightnessAdjust()));
    }
    if ( adaptation.isGiven() ) {
        context.setStaticAdaptationMethod((ToneMapAdaptationMethod)(adaptation.getValue()));
    }
    if ( worldAdaptationLuminance.isGiven() ) {
        context.setRealWorldAdaptionLuminance(worldAdaptationLuminance.getValue());
    }
    if ( maximumDisplayLuminance.isGiven() ) {
        context.setMaximumDisplayLuminance(maximumDisplayLuminance.getValue());
    }
    if ( maximumDisplayContrast.isGiven() ) {
        context.setMaximumDisplayContrast(maximumDisplayContrast.getValue());
    }
    if ( gamma.isGiven() ) {
        context.setGamma(ColorRgb(gamma.getValue(), gamma.getValue(), gamma.getValue()));
    }
    if ( gammaRgb.isGiven() ) {
        context.setGamma(gammaRgb.getValue());
    }
    if ( red.isGiven() || green.isGiven() || blue.isGiven() || white.isGiven() ) {
        const Cie &c = context.getColorSpace();
        context.setColorSpace(Cie(
            red.isGiven() ? red.getValue().x() : c.getRedX(), red.isGiven() ? red.getValue().y() : c.getRedY(),
            green.isGiven() ? green.getValue().x() : c.getGreenX(),
            green.isGiven() ? green.getValue().y() : c.getGreenY(),
            blue.isGiven() ? blue.getValue().x() : c.getBlueX(), blue.isGiven() ? blue.getValue().y() : c.getBlueY(),
            white.isGiven() ? white.getValue().x() : c.getWhiteX(),
            white.isGiven() ? white.getValue().y() : c.getWhiteY()));
    }
    ToneMap::recomputeGammaTables(context, context.getGamma(), epsilon);
}
