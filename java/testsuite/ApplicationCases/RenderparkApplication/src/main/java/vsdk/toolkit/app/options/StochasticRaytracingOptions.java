package vsdk.toolkit.app.options;

import vsdk.toolkit.common.commandLineOptions.ChoiceOption;
import vsdk.toolkit.common.commandLineOptions.CommandLineChoice;
import vsdk.toolkit.common.commandLineOptions.CommandLineOptionGroup;
import vsdk.toolkit.common.commandLineOptions.FlagOption;
import vsdk.toolkit.common.commandLineOptions.IntegerOption;
import vsdk.toolkit.raycasting.stochasticRaytracing.RayTracingLightMode;
import vsdk.toolkit.raycasting.stochasticRaytracing.RayTracingRadMode;
import vsdk.toolkit.raycasting.stochasticRaytracing.RayTracingSamplingMode;
import vsdk.toolkit.raycasting.stochasticRaytracing.StochasticRayTracingState;

/**
The options of the stochastic raytracing method
*/
public class StochasticRaytracingOptions extends CommandLineOptionGroup {
    private static final CommandLineChoice[] RADIANCE_MODES = {
        new CommandLineChoice("none", RayTracingRadMode.STORED_NONE.ordinal(),
            "No stored radiance: pure stochastic raytracing"),
        new CommandLineChoice("direct", RayTracingRadMode.STORED_DIRECT.ordinal(),
            "Stored direct illumination and final gathers"),
        new CommandLineChoice("indirect", RayTracingRadMode.STORED_INDIRECT.ordinal(),
            "Stored indirect illumination and final gathers"),
        new CommandLineChoice("photon-map", RayTracingRadMode.STORED_PHOTON_MAP.ordinal(), "Photon map radiance")
    };

    private static final CommandLineChoice[] LIGHT_MODES = {
        new CommandLineChoice("power", RayTracingLightMode.POWER_LIGHTS.ordinal(), "Light sources sampled by power"),
        new CommandLineChoice("important", RayTracingLightMode.IMPORTANT_LIGHTS.ordinal(),
            "Light sources sampled by importance"),
        new CommandLineChoice("all", RayTracingLightMode.ALL_LIGHTS.ordinal(), "Every light source")
    };

    private static final CommandLineChoice[] REFLECTION_SAMPLINGS = {
        new CommandLineChoice("bsdf", RayTracingSamplingMode.BRDF_SAMPLING.ordinal(), "Sampling by the BSDF"),
        new CommandLineChoice("classical", RayTracingSamplingMode.CLASSICAL_SAMPLING.ordinal(),
            "Classical raytracing")
    };

    private final IntegerOption samplesPerPixel;
    private final FlagOption progressive;
    private final ChoiceOption radianceMode;
    private final FlagOption lightSampling;
    private final ChoiceOption lightMode;
    private final IntegerOption lightSamples;
    private final IntegerOption scatterSamples;
    private final FlagOption firstDiffuseGlossy;
    private final IntegerOption firstDiffuseGlossySamples;
    private final FlagOption separateSpecular;
    private final ChoiceOption reflectionSampling;
    private final IntegerOption minimumPathLength;
    private final IntegerOption maximumPathLength;
    private final FlagOption directBackground;
    private final FlagOption indirectBackground;

    public StochasticRaytracingOptions(ChoiceOption raytracingMethod, int stochasticRaytracingValue) {
        super("stochastic-raytracing", "Stochastic raytracing options");
        samplesPerPixel = new IntegerOption("stochastic-raytracing-samples-per-pixel", "N", "Samples of each pixel.",
            1);
        progressive = new FlagOption("stochastic-raytracing-progressive", "Refine the image progressively.", true,
            true);
        radianceMode = new ChoiceOption("stochastic-raytracing-radiance-mode", "MODE",
            "Radiance stored by the radiance method that the raytracer reads.", RADIANCE_MODES,
            RayTracingRadMode.STORED_NONE.ordinal());
        lightSampling = new FlagOption("stochastic-raytracing-light-sampling",
            "Sample the light sources (next event estimation).", true, true);
        lightMode = new ChoiceOption("stochastic-raytracing-light-mode", "MODE",
            "Light sources of the light sampling.", LIGHT_MODES, RayTracingLightMode.ALL_LIGHTS.ordinal());
        lightSamples = new IntegerOption("stochastic-raytracing-light-samples", "N", "Light samples of each hit.", 1);
        scatterSamples = new IntegerOption("stochastic-raytracing-scatter-samples", "N",
            "Scattered rays of each hit.", 1);
        firstDiffuseGlossy = new FlagOption("stochastic-raytracing-first-diffuse-glossy",
            "Take another number of samples at the first diffuse or glossy hit.", false, true);
        firstDiffuseGlossySamples = new IntegerOption("stochastic-raytracing-first-diffuse-glossy-samples", "N",
            "Scattered rays of the first diffuse or glossy hit.", 36);
        separateSpecular = new FlagOption("stochastic-raytracing-separate-specular",
            "Sample the specular reflection apart.", false, true);
        reflectionSampling = new ChoiceOption("stochastic-raytracing-reflection-sampling", "MODE",
            "Sampling of the reflected rays.", REFLECTION_SAMPLINGS, RayTracingSamplingMode.BRDF_SAMPLING.ordinal());
        minimumPathLength = new IntegerOption("stochastic-raytracing-min-path-length", "N",
            "Length of the paths before Russian roulette.", 5);
        maximumPathLength = new IntegerOption("stochastic-raytracing-max-path-length", "N",
            "Maximum length of the paths.", 7);
        directBackground = new FlagOption("stochastic-raytracing-direct-background",
            "Add the background seen directly.", false, true);
        indirectBackground = new FlagOption("stochastic-raytracing-indirect-background",
            "Add the background seen after a reflection.", true, true);
        samplesPerPixel.setMinimum(1);
        lightSamples.setMinimum(1);
        scatterSamples.setMinimum(1);
        firstDiffuseGlossySamples.setMinimum(1);
        minimumPathLength.setMinimum(0);
        maximumPathLength.setMinimum(0);
        addOption(samplesPerPixel);
        addOption(progressive);
        addOption(radianceMode);
        addOption(lightSampling);
        addOption(lightMode);
        addOption(lightSamples);
        addOption(scatterSamples);
        addOption(firstDiffuseGlossy);
        addOption(firstDiffuseGlossySamples);
        addOption(separateSpecular);
        addOption(reflectionSampling);
        addOption(minimumPathLength);
        addOption(maximumPathLength);
        addOption(directBackground);
        addOption(indirectBackground);
        setRequirement(raytracingMethod, stochasticRaytracingValue);
    }

    private static int toInt(boolean value) {
        return value ? 1 : 0;
    }

    public void applyTo(StochasticRayTracingState state) {
        if ( samplesPerPixel.isGiven() ) {
            state.samplesPerPixel = samplesPerPixel.getValue();
        }
        if ( progressive.isGiven() ) {
            state.progressiveTracing = toInt(progressive.getValue());
        }
        if ( radianceMode.isGiven() ) {
            state.radMode = RayTracingRadMode.values()[radianceMode.getValue()];
        }
        if ( lightSampling.isGiven() ) {
            state.nextEvent = toInt(lightSampling.getValue());
        }
        if ( lightMode.isGiven() ) {
            state.lightMode = RayTracingLightMode.values()[lightMode.getValue()];
        }
        if ( lightSamples.isGiven() ) {
            state.nextEventSamples = lightSamples.getValue();
        }
        if ( scatterSamples.isGiven() ) {
            state.scatterSamples = scatterSamples.getValue();
        }
        if ( firstDiffuseGlossy.isGiven() ) {
            state.differentFirstDG = toInt(firstDiffuseGlossy.getValue());
        }
        if ( firstDiffuseGlossySamples.isGiven() ) {
            state.firstDGSamples = firstDiffuseGlossySamples.getValue();
        }
        if ( separateSpecular.isGiven() ) {
            state.separateSpecular = toInt(separateSpecular.getValue());
        }
        if ( reflectionSampling.isGiven() ) {
            state.reflectionSampling = RayTracingSamplingMode.values()[reflectionSampling.getValue()];
        }
        if ( minimumPathLength.isGiven() ) {
            state.minPathDepth = minimumPathLength.getValue();
        }
        if ( maximumPathLength.isGiven() ) {
            state.maxPathDepth = maximumPathLength.getValue();
        }
        if ( directBackground.isGiven() ) {
            state.backgroundDirect = toInt(directBackground.getValue());
        }
        if ( indirectBackground.isGiven() ) {
            state.backgroundIndirect = toInt(indirectBackground.getValue());
        }
    }
}
