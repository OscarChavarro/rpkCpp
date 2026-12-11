#include "options/BatchOutputOptions.h"

BatchOutputOptions::BatchOutputOptions():
    CommandLineOptionGroup("batch", "Batch options"),
    iterations("iterations", "N", "Iterations of the radiance method.", 1),
    radianceImageOutput("radiance-image-output", "FORMAT", "Image file of the radiance solution, a printf "
        "format that may take the iteration number (%d).", nullptr),
    radianceModelOutput("radiance-model-output", "FORMAT", "VRML model file of the radiance solution, a printf "
        "format that may take the iteration number (%d).", nullptr),
    raytracingImageOutput("raytracing-image-output", "Image file of the raytracing method, written after the "
        "last iteration.", nullptr),
    saveEvery("save-every", "N", "Write the radiance image every N iterations (the model at every one).", 10),
    saveLastOnly("save-last-only", "Write the radiance image and model only after the last iteration.", false,
        false),
    timings("timings", "Print the time of each iteration and of the raytracing.", false, false)
{
    iterations.setMinimum(0);
    saveEvery.setMinimum(1);
    addOption(iterations);
    addOption(radianceImageOutput);
    addOption(radianceModelOutput);
    addOption(raytracingImageOutput);
    addOption(saveEvery);
    addOption(saveLastOnly);
    addOption(timings);
}

int
BatchOutputOptions::getIterations() const {
    return iterations.getValue();
}

const char *
BatchOutputOptions::getRadianceImageOutput() const {
    return radianceImageOutput.getValue().c_str();
}

const char *
BatchOutputOptions::getRadianceModelOutput() const {
    return radianceModelOutput.getValue().c_str();
}

const char *
BatchOutputOptions::getRaytracingImageOutput() const {
    return raytracingImageOutput.getValue().c_str();
}

int
BatchOutputOptions::getSaveEvery() const {
    return saveEvery.getValue();
}

bool
BatchOutputOptions::isSaveLastOnly() const {
    return saveLastOnly.getValue();
}

bool
BatchOutputOptions::isTimingsEnabled() const {
    return timings.getValue();
}
