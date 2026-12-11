package vsdk.toolkit.app.options;

import vsdk.toolkit.common.commandLineOptions.ChoiceOption;
import vsdk.toolkit.common.commandLineOptions.CommandLineChoice;
import vsdk.toolkit.common.commandLineOptions.CommandLineOptionGroup;
import vsdk.toolkit.common.commandLineOptions.IntegerOption;
import vsdk.toolkit.raycasting.simple.RayMatterFilterType;
import vsdk.toolkit.raycasting.simple.RayMatterState;

/**
The options of the ray matting method
*/
public class RayMattingOptions extends CommandLineOptionGroup {
    private static final CommandLineChoice[] PIXEL_FILTERS = {
        new CommandLineChoice("box", RayMatterFilterType.BOX_FILTER.ordinal(), "Box filter"),
        new CommandLineChoice("tent", RayMatterFilterType.TENT_FILTER.ordinal(), "Tent filter"),
        new CommandLineChoice("gaussian-sqrt2", RayMatterFilterType.GAUSS_FILTER.ordinal(),
            "Gaussian filter, standard deviation 1/sqrt(2)"),
        new CommandLineChoice("gaussian-half", RayMatterFilterType.GAUSS2_FILTER.ordinal(),
            "Gaussian filter, standard deviation 1/2")
    };

    private final IntegerOption samplesPerPixel;
    private final ChoiceOption pixelFilter;

    public RayMattingOptions(ChoiceOption raytracingMethod, int rayMattingValue) {
        super("ray-matting", "Ray matting options");
        samplesPerPixel = new IntegerOption("ray-matting-samples-per-pixel", "N", "Samples of each pixel.", 8);
        pixelFilter = new ChoiceOption("ray-matting-pixel-filter", "FILTER", "Filter of the pixel samples.",
            PIXEL_FILTERS, RayMatterFilterType.TENT_FILTER.ordinal());
        samplesPerPixel.setMinimum(1);
        addOption(samplesPerPixel);
        addOption(pixelFilter);
        setRequirement(raytracingMethod, rayMattingValue);
    }

    public void applyTo(RayMatterState state) {
        if ( samplesPerPixel.isGiven() ) {
            state.samplesPerPixel = samplesPerPixel.getValue();
        }
        if ( pixelFilter.isGiven() ) {
            state.filter = RayMatterFilterType.values()[pixelFilter.getValue()];
        }
    }
}
