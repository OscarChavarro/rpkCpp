#ifdef RAYTRACING_ENABLED

#include "app/options/RayMattingOptions.h"

const CommandLineChoice RayMattingOptions::PIXEL_FILTERS[] = {
    CommandLineChoice("box", BOX_FILTER, "Box filter"),
    CommandLineChoice("tent", TENT_FILTER, "Tent filter"),
    CommandLineChoice("gaussian-sqrt2", GAUSS_FILTER, "Gaussian filter, standard deviation 1/sqrt(2)"),
    CommandLineChoice("gaussian-half", GAUSS2_FILTER, "Gaussian filter, standard deviation 1/2")
};

RayMattingOptions::RayMattingOptions(const ChoiceOption &raytracingMethod, int rayMattingValue):
    CommandLineOptionGroup("ray-matting", "Ray matting options"),
    samplesPerPixel("ray-matting-samples-per-pixel", "N", "Samples of each pixel.", 8),
    pixelFilter("ray-matting-pixel-filter", "FILTER", "Filter of the pixel samples.", PIXEL_FILTERS,
        PIXEL_FILTER_COUNT, TENT_FILTER)
{
    samplesPerPixel.setMinimum(1);
    addOption(samplesPerPixel);
    addOption(pixelFilter);
    setRequirement(raytracingMethod, rayMattingValue);
}

void
RayMattingOptions::applyTo(RayMatterState &state) const {
    if ( samplesPerPixel.isGiven() ) {
        state.samplesPerPixel = samplesPerPixel.getValue();
    }
    if ( pixelFilter.isGiven() ) {
        state.filter = (RayMatterFilterType)(pixelFilter.getValue());
    }
}

#endif
