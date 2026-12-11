#ifdef RAYTRACING_ENABLED

#include <cstring>

#include "java/lang/StringBuilder.h"
#include "options/BidirectionalPathTracingOptions.h"

BidirectionalPathTracingOptions::BidirectionalPathTracingOptions(
    const ChoiceOption &raytracingMethod,
    int bidirectionalPathTracingValue):
    CommandLineOptionGroup("bidirectional-path-tracing", "Bidirectional path tracing options"),
    samplesPerPixel("bidirectional-path-tracing-samples-per-pixel", "N", "Samples of each pixel.", 1),
    progressive("bidirectional-path-tracing-progressive", "Refine the image progressively.", true, true),
    maximumEyePathLength("bidirectional-path-tracing-max-eye-path-length", "N", "Maximum length of the eye "
        "paths.", 7),
    maximumLightPathLength("bidirectional-path-tracing-max-light-path-length", "N", "Maximum length of the light "
        "paths.", 7),
    maximumPathLength("bidirectional-path-tracing-max-path-length", "N", "Maximum length of the joined paths.", 7),
    minimumPathLength("bidirectional-path-tracing-min-path-length", "N", "Length of the paths before Russian "
        "roulette.", 2),
    lightImportance("bidirectional-path-tracing-light-importance", "Sample the light sources by importance.",
        true, true),
    regularExpressions("bidirectional-path-tracing-regular-expressions", "Select the paths by the regular "
        "expressions below.", false, false),
    emitted("bidirectional-path-tracing-emitted", "Compute the emitted radiance of the paths of "
        "--bidirectional-path-tracing-emitted-expression.", true, true),
    emittedExpression("bidirectional-path-tracing-emitted-expression", "E", "Regular expression of the paths of "
        "the emitted radiance.", "(LX)(X)*(EX)"),
    direct("bidirectional-path-tracing-direct", "Compute the direct radiance of the paths of "
        "--bidirectional-path-tracing-direct-expression.", false, true),
    directExpression("bidirectional-path-tracing-direct-expression", "E", "Regular expression of the paths of the "
        "direct radiance.", "(LX)(G|S)(X)*(EX),(LX)(EX)"),
    indirect("bidirectional-path-tracing-indirect", "Compute the indirect radiance of the paths of "
        "--bidirectional-path-tracing-indirect-expression.", false, true),
    indirectExpression("bidirectional-path-tracing-indirect-expression", "E", "Regular expression of the paths "
        "of the indirect radiance.", "(LX)(G|S)(X)*(EX),(LX)(EX)")
{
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

java::String
BidirectionalPathTracingOptions::checkExpressions() const {
    const StringOption *expressions[] = {&emittedExpression, &directExpression, &indirectExpression};
    for ( int i = 0; i < 3; i++ ) {
        if ( expressions[i]->getValue().length() >= BidirectionalPathRaytracerConfig::MAX_REGEXP_SIZE ) {
            java::StringBuilder message;
            message.append("--").append(expressions[i]->getName()).append(" is longer than ")
                .append(BidirectionalPathRaytracerConfig::MAX_REGEXP_SIZE - 1).append(" characters");
            return message.toString();
        }
    }
    return java::String("");
}

void
BidirectionalPathTracingOptions::copyExpression(char *target, const StringOption &option) {
    if ( option.isGiven() ) {
        std::strncpy(target, option.getValue().c_str(), BidirectionalPathRaytracerConfig::MAX_REGEXP_SIZE - 1);
        target[BidirectionalPathRaytracerConfig::MAX_REGEXP_SIZE - 1] = '\0';
    }
}

void
BidirectionalPathTracingOptions::applyTo(BidirectionalPathTracingState &state) const {
    BidirectionalPathRaytracerConfig &config = state.baseConfig;
    if ( samplesPerPixel.isGiven() ) {
        config.samplesPerPixel = samplesPerPixel.getValue();
    }
    if ( progressive.isGiven() ) {
        config.progressiveTracing = progressive.getValue();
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
        config.sampleImportantLights = lightImportance.getValue();
    }
    if ( regularExpressions.isGiven() ) {
        config.useSpars = regularExpressions.getValue();
    }
    if ( emitted.isGiven() ) {
        config.doLe = emitted.getValue();
    }
    copyExpression(config.leRegExp, emittedExpression);
    if ( direct.isGiven() ) {
        config.doLD = direct.getValue();
    }
    copyExpression(config.ldRegExp, directExpression);
    if ( indirect.isGiven() ) {
        config.doLI = indirect.getValue();
    }
    copyExpression(config.liRegExp, indirectExpression);
}

#endif
