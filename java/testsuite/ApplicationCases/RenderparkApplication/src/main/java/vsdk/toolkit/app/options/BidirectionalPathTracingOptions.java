package vsdk.toolkit.app.options;

import vsdk.toolkit.common.commandLineOptions.ChoiceOption;
import vsdk.toolkit.common.commandLineOptions.CommandLineOptionGroup;
import vsdk.toolkit.common.commandLineOptions.FlagOption;
import vsdk.toolkit.common.commandLineOptions.IntegerOption;
import vsdk.toolkit.common.commandLineOptions.StringOption;
import vsdk.toolkit.raycasting.bidirectionalRaytracing.BidirectionalPathRaytracerConfig;
import vsdk.toolkit.raycasting.bidirectionalRaytracing.BidirectionalPathTracingState;

/**
The options of the bidirectional path tracing method
*/
public class BidirectionalPathTracingOptions extends CommandLineOptionGroup {
    private final IntegerOption samplesPerPixel;
    private final FlagOption progressive;
    private final IntegerOption maximumEyePathLength;
    private final IntegerOption maximumLightPathLength;
    private final IntegerOption maximumPathLength;
    private final IntegerOption minimumPathLength;
    private final FlagOption lightImportance;
    private final FlagOption regularExpressions;
    private final FlagOption emitted;
    private final StringOption emittedExpression;
    private final FlagOption direct;
    private final StringOption directExpression;
    private final FlagOption indirect;
    private final StringOption indirectExpression;

    public BidirectionalPathTracingOptions(ChoiceOption raytracingMethod, int bidirectionalPathTracingValue) {
        super("bidirectional-path-tracing", "Bidirectional path tracing options");
        samplesPerPixel = new IntegerOption("bidirectional-path-tracing-samples-per-pixel", "N",
            "Samples of each pixel.", 1);
        progressive = new FlagOption("bidirectional-path-tracing-progressive", "Refine the image progressively.",
            true, true);
        maximumEyePathLength = new IntegerOption("bidirectional-path-tracing-max-eye-path-length", "N",
            "Maximum length of the eye paths.", 7);
        maximumLightPathLength = new IntegerOption("bidirectional-path-tracing-max-light-path-length", "N",
            "Maximum length of the light paths.", 7);
        maximumPathLength = new IntegerOption("bidirectional-path-tracing-max-path-length", "N",
            "Maximum length of the joined paths.", 7);
        minimumPathLength = new IntegerOption("bidirectional-path-tracing-min-path-length", "N",
            "Length of the paths before Russian roulette.", 2);
        lightImportance = new FlagOption("bidirectional-path-tracing-light-importance",
            "Sample the light sources by importance.", true, true);
        regularExpressions = new FlagOption("bidirectional-path-tracing-regular-expressions",
            "Select the paths by the regular expressions below.", false, false);
        emitted = new FlagOption("bidirectional-path-tracing-emitted",
            "Compute the emitted radiance of the paths of --bidirectional-path-tracing-emitted-expression.", true,
            true);
        emittedExpression = new StringOption("bidirectional-path-tracing-emitted-expression", "E",
            "Regular expression of the paths of the emitted radiance.", "(LX)(X)*(EX)");
        direct = new FlagOption("bidirectional-path-tracing-direct",
            "Compute the direct radiance of the paths of --bidirectional-path-tracing-direct-expression.", false,
            true);
        directExpression = new StringOption("bidirectional-path-tracing-direct-expression", "E",
            "Regular expression of the paths of the direct radiance.", "(LX)(G|S)(X)*(EX),(LX)(EX)");
        indirect = new FlagOption("bidirectional-path-tracing-indirect",
            "Compute the indirect radiance of the paths of --bidirectional-path-tracing-indirect-expression.", false,
            true);
        indirectExpression = new StringOption("bidirectional-path-tracing-indirect-expression", "E",
            "Regular expression of the paths of the indirect radiance.", "(LX)(G|S)(X)*(EX),(LX)(EX)");
        samplesPerPixel.setMinimum(1);
        maximumEyePathLength.setMinimum(0);
        maximumLightPathLength.setMinimum(0);
        maximumPathLength.setMinimum(0);
        minimumPathLength.setMinimum(0);
        addOption(samplesPerPixel);
        addOption(progressive);
        addOption(maximumEyePathLength);
        addOption(maximumLightPathLength);
        addOption(maximumPathLength);
        addOption(minimumPathLength);
        addOption(lightImportance);
        addOption(regularExpressions);
        addOption(emitted);
        addOption(emittedExpression);
        addOption(direct);
        addOption(directExpression);
        addOption(indirect);
        addOption(indirectExpression);
        setRequirement(raytracingMethod, bidirectionalPathTracingValue);
    }

    private static int toInt(boolean value) {
        return value ? 1 : 0;
    }

    /**
    @return empty when the regular expressions fit the state; else the
    problem
    */
    public String checkExpressions() {
        final StringOption[] expressions = {emittedExpression, directExpression, indirectExpression};
        for ( StringOption expression : expressions ) {
            if ( expression.getValue().length() >= BidirectionalPathRaytracerConfig.MAX_REGEXP_SIZE ) {
                return "--" + expression.getName() + " is longer than "
                    + (BidirectionalPathRaytracerConfig.MAX_REGEXP_SIZE - 1) + " characters";
            }
        }
        return "";
    }

    /**
    The expression given, cut to the size of the state, or the old value when
    not given
    */
    private static String copyExpression(String target, StringOption option) {
        if ( !option.isGiven() ) {
            return target;
        }
        final String value = option.getValue();
        if ( value.length() > BidirectionalPathRaytracerConfig.MAX_REGEXP_SIZE - 1 ) {
            return value.substring(0, BidirectionalPathRaytracerConfig.MAX_REGEXP_SIZE - 1);
        }
        return value;
    }

    public void applyTo(BidirectionalPathTracingState state) {
        final BidirectionalPathRaytracerConfig config = state.baseConfig;
        if ( samplesPerPixel.isGiven() ) {
            config.samplesPerPixel = samplesPerPixel.getValue();
        }
        if ( progressive.isGiven() ) {
            config.progressiveTracing = toInt(progressive.getValue());
        }
        if ( maximumEyePathLength.isGiven() ) {
            config.maximumEyePathDepth = maximumEyePathLength.getValue();
        }
        if ( maximumLightPathLength.isGiven() ) {
            config.maximumLightPathDepth = maximumLightPathLength.getValue();
        }
        if ( maximumPathLength.isGiven() ) {
            config.maximumPathDepth = maximumPathLength.getValue();
        }
        if ( minimumPathLength.isGiven() ) {
            config.minimumPathDepth = minimumPathLength.getValue();
        }
        if ( lightImportance.isGiven() ) {
            config.sampleImportantLights = toInt(lightImportance.getValue());
        }
        if ( regularExpressions.isGiven() ) {
            config.useSpars = toInt(regularExpressions.getValue());
        }
        if ( emitted.isGiven() ) {
            config.doLe = toInt(emitted.getValue());
        }
        config.leRegExp = copyExpression(config.leRegExp, emittedExpression);
        if ( direct.isGiven() ) {
            config.doLD = toInt(direct.getValue());
        }
        config.ldRegExp = copyExpression(config.ldRegExp, directExpression);
        if ( indirect.isGiven() ) {
            config.doLI = toInt(indirect.getValue());
        }
        config.liRegExp = copyExpression(config.liRegExp, indirectExpression);
    }
}
