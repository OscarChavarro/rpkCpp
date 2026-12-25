#ifdef RAYTRACING_ENABLED

#include "app/options/StochasticRaytracingOptions.h"

const CommandLineChoice StochasticRaytracingOptions::RADIANCE_MODES[] = {
    CommandLineChoice("none", STORED_NONE, "No stored radiance: pure stochastic raytracing"),
    CommandLineChoice("direct", STORED_DIRECT, "Stored direct illumination and final gathers"),
    CommandLineChoice("indirect", STORED_INDIRECT, "Stored indirect illumination and final gathers"),
    CommandLineChoice("photon-map", STORED_PHOTON_MAP, "Photon map radiance")
};

const CommandLineChoice StochasticRaytracingOptions::LIGHT_MODES[] = {
    CommandLineChoice("power", POWER_LIGHTS, "Light sources sampled by power"),
    CommandLineChoice("important", IMPORTANT_LIGHTS, "Light sources sampled by importance"),
    CommandLineChoice("all", ALL_LIGHTS, "Every light source")
};

const CommandLineChoice StochasticRaytracingOptions::REFLECTION_SAMPLINGS[] = {
    CommandLineChoice("bsdf", BRDF_SAMPLING, "Sampling by the BSDF"),
    CommandLineChoice("classical", CLASSICAL_SAMPLING, "Classical raytracing")
};

StochasticRaytracingOptions::StochasticRaytracingOptions(
    const ChoiceOption &raytracingMethod,
    int stochasticRaytracingValue):
    CommandLineOptionGroup("stochastic-raytracing", "Stochastic raytracing options"),
    samplesPerPixel("stochastic-raytracing-samples-per-pixel", "N", "Samples of each pixel.", 1),
    progressive("stochastic-raytracing-progressive", "Refine the image progressively.", true, true),
    radianceMode("stochastic-raytracing-radiance-mode", "MODE", "Radiance stored by the radiance method that "
        "the raytracer reads.", RADIANCE_MODES, RADIANCE_MODE_COUNT, STORED_NONE),
    lightSampling("stochastic-raytracing-light-sampling", "Sample the light sources (next event estimation).",
        true, true),
    lightMode("stochastic-raytracing-light-mode", "MODE", "Light sources of the light sampling.", LIGHT_MODES,
        LIGHT_MODE_COUNT, ALL_LIGHTS),
    lightSamples("stochastic-raytracing-light-samples", "N", "Light samples of each hit.", 1),
    scatterSamples("stochastic-raytracing-scatter-samples", "N", "Scattered rays of each hit.", 1),
    firstDiffuseGlossy("stochastic-raytracing-first-diffuse-glossy", "Take another number of samples at the "
        "first diffuse or glossy hit.", false, true),
    firstDiffuseGlossySamples("stochastic-raytracing-first-diffuse-glossy-samples", "N", "Scattered rays of the "
        "first diffuse or glossy hit.", 36),
    separateSpecular("stochastic-raytracing-separate-specular", "Sample the specular reflection apart.", false,
        true),
    reflectionSampling("stochastic-raytracing-reflection-sampling", "MODE", "Sampling of the reflected rays.",
        REFLECTION_SAMPLINGS, REFLECTION_SAMPLING_COUNT, BRDF_SAMPLING),
    minimumPathLength("stochastic-raytracing-min-path-length", "N", "Length of the paths before Russian "
        "roulette.", 5),
    maximumPathLength("stochastic-raytracing-max-path-length", "N", "Maximum length of the paths.", 7),
    directBackground("stochastic-raytracing-direct-background", "Add the background seen directly.", false,
        true),
    indirectBackground("stochastic-raytracing-indirect-background", "Add the background seen after a "
        "reflection.", true, true)
{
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

void
StochasticRaytracingOptions::applyTo(StochasticRayTracingState &state) const {
    if ( samplesPerPixel.isGiven() ) {
        state.samplesPerPixel = samplesPerPixel.getValue();
    }
    if ( progressive.isGiven() ) {
        state.progressiveTracing = progressive.getValue();
    }
    if ( radianceMode.isGiven() ) {
        state.radMode = (RayTracingRadMode)(radianceMode.getValue());
    }
    if ( lightSampling.isGiven() ) {
        state.nextEvent = lightSampling.getValue();
    }
    if ( lightMode.isGiven() ) {
        state.lightMode = (RayTracingLightMode)(lightMode.getValue());
    }
    if ( lightSamples.isGiven() ) {
        state.nextEventSamples = lightSamples.getValue();
    }
    if ( scatterSamples.isGiven() ) {
        state.scatterSamples = scatterSamples.getValue();
    }
    if ( firstDiffuseGlossy.isGiven() ) {
        state.differentFirstDG = firstDiffuseGlossy.getValue();
    }
    if ( firstDiffuseGlossySamples.isGiven() ) {
        state.firstDGSamples = firstDiffuseGlossySamples.getValue();
    }
    if ( separateSpecular.isGiven() ) {
        state.separateSpecular = separateSpecular.getValue();
    }
    if ( reflectionSampling.isGiven() ) {
        state.reflectionSampling = (RayTracingSamplingMode)(reflectionSampling.getValue());
    }
    if ( minimumPathLength.isGiven() ) {
        state.minPathDepth = minimumPathLength.getValue();
    }
    if ( maximumPathLength.isGiven() ) {
        state.maxPathDepth = maximumPathLength.getValue();
    }
    if ( directBackground.isGiven() ) {
        state.backgroundDirect = directBackground.getValue();
    }
    if ( indirectBackground.isGiven() ) {
        state.backgroundIndirect = indirectBackground.getValue();
    }
}

#endif
