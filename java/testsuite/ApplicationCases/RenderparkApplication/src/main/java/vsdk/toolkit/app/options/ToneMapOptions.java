package vsdk.toolkit.app.options;

import vsdk.toolkit.common.color.Cie;
import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.common.color.toneMapping.ToneMap;
import vsdk.toolkit.common.color.toneMapping.ToneMapAdaptationMethod;
import vsdk.toolkit.common.color.toneMapping.ToneMappingContext;
import vsdk.toolkit.common.commandLineOptions.ChoiceOption;
import vsdk.toolkit.common.commandLineOptions.ColorRgbOption;
import vsdk.toolkit.common.commandLineOptions.CommandLineChoice;
import vsdk.toolkit.common.commandLineOptions.CommandLineOptionGroup;
import vsdk.toolkit.common.commandLineOptions.DoubleOption;
import vsdk.toolkit.common.commandLineOptions.Vector2DdOption;
import vsdk.toolkit.mathCore.linealAlgebra.Vector2Dd;

/**
The tone mapping and the color space of the display
*/
public class ToneMapOptions extends CommandLineOptionGroup {
    private static final CommandLineChoice[] TONE_MAPS = {
        new CommandLineChoice("lightness", 0, "Lightness mapping"),
        new CommandLineChoice("tumblin-rushmeier", 1, "Tumblin and Rushmeier's mapping"),
        new CommandLineChoice("ward", 2, "Ward's mapping"),
        new CommandLineChoice("revised-tumblin-rushmeier", 3, "Revised Tumblin and Rushmeier's mapping"),
        new CommandLineChoice("ferwerda", 4, "Ferwerda's mapping (partial)")
    };

    // The names of RpkApplication.selectToneMapByName, by choice value
    private static final String[] TONE_MAP_CLASS_NAMES = {
        "Lightness", "TumblinRushmeier", "Ward", "RevisedTR", "Ferwerda"
    };

    private static final CommandLineChoice[] ADAPTATIONS = {
        new CommandLineChoice("none", ToneMapAdaptationMethod.TMA_NONE.ordinal(),
            "Keep --tone-map-world-adaptation-luminance"),
        new CommandLineChoice("average", ToneMapAdaptationMethod.TMA_AVERAGE.ordinal(),
            "Average luminance of the scene"),
        new CommandLineChoice("median", ToneMapAdaptationMethod.TMA_MEDIAN.ordinal(), "Median luminance of the scene")
    };

    private final ChoiceOption toneMap;
    private final DoubleOption brightness;
    private final ChoiceOption adaptation;
    private final DoubleOption worldAdaptationLuminance;
    private final DoubleOption maximumDisplayLuminance;
    private final DoubleOption maximumDisplayContrast;
    private final DoubleOption gamma;
    private final ColorRgbOption gammaRgb;
    private final Vector2DdOption red;
    private final Vector2DdOption green;
    private final Vector2DdOption blue;
    private final Vector2DdOption white;

    public ToneMapOptions() {
        super("tone-map", "Tone mapping options");
        toneMap = new ChoiceOption("tone-map", "METHOD", "Tone mapping method.", TONE_MAPS, 0);
        brightness = new DoubleOption("tone-map-brightness", "F",
            "Brightness adjustment: the radiance is scaled by 2 to the F.", 0.0);
        adaptation = new ChoiceOption("tone-map-adaptation", "METHOD", "Estimate of the world adaptation luminance.",
            ADAPTATIONS, ToneMapAdaptationMethod.TMA_MEDIAN.ordinal());
        worldAdaptationLuminance = new DoubleOption("tone-map-world-adaptation-luminance", "CD_M2",
            "World adaptation luminance, in cd/m^2.", 10.0);
        maximumDisplayLuminance = new DoubleOption("tone-map-max-display-luminance", "CD_M2",
            "Maximum luminance of the display, in cd/m^2.", 100.0);
        maximumDisplayContrast = new DoubleOption("tone-map-max-display-contrast", "F",
            "Maximum contrast of the display.", 50.0);
        gamma = new DoubleOption("tone-map-gamma", "GAMMA", "Gamma of the display, the same for the three channels.",
            1.7);
        gammaRgb = new ColorRgbOption("tone-map-gamma-rgb", "R G B",
            "Gamma of the display for each channel, in place of --tone-map-gamma.");
        red = new Vector2DdOption("color-space-red", "X Y", "CIE xy chromaticity of the red primary of the display.",
            new Vector2Dd(0.64, 0.33));
        green = new Vector2DdOption("color-space-green", "X Y",
            "CIE xy chromaticity of the green primary of the display.", new Vector2Dd(0.29, 0.6));
        blue = new Vector2DdOption("color-space-blue", "X Y",
            "CIE xy chromaticity of the blue primary of the display.", new Vector2Dd(0.15, 0.06));
        white = new Vector2DdOption("color-space-white", "X Y",
            "CIE xy chromaticity of the white point of the display.", new Vector2Dd(0.333333333333, 0.333333333333));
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

    /**
    The name of the tone map for `RpkApplication.selectToneMapByName`
    ("Lightness", "TumblinRushmeier", "Ward", "RevisedTR", "Ferwerda")
    */
    public String getToneMapName() {
        return TONE_MAP_CLASS_NAMES[toneMap.getValue()];
    }

    /**
    Writes the options given into the context, and recomputes its gamma
    tables
    */
    public void applyTo(ToneMappingContext context, double epsilon) {
        if ( brightness.isGiven() ) {
            context.setBrightnessAdjust(brightness.getValue());
            context.setPowBrightnessAdjust(Math.pow(2.0, context.getBrightnessAdjust()));
        }
        if ( adaptation.isGiven() ) {
            context.setStaticAdaptationMethod(ToneMapAdaptationMethod.values()[adaptation.getValue()]);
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
            context.setGamma(new ColorRgb(gamma.getValue(), gamma.getValue(), gamma.getValue()));
        }
        if ( gammaRgb.isGiven() ) {
            context.setGamma(gammaRgb.getValue());
        }
        if ( red.isGiven() || green.isGiven() || blue.isGiven() || white.isGiven() ) {
            final Cie c = context.getColorSpace();
            context.setColorSpace(new Cie(
                red.isGiven() ? red.getValue().x() : c.getRedX(), red.isGiven() ? red.getValue().y() : c.getRedY(),
                green.isGiven() ? green.getValue().x() : c.getGreenX(),
                green.isGiven() ? green.getValue().y() : c.getGreenY(),
                blue.isGiven() ? blue.getValue().x() : c.getBlueX(),
                blue.isGiven() ? blue.getValue().y() : c.getBlueY(),
                white.isGiven() ? white.getValue().x() : c.getWhiteX(),
                white.isGiven() ? white.getValue().y() : c.getWhiteY()));
        }
        ToneMap.recomputeGammaTables(context, context.getGamma(), epsilon);
    }
}
