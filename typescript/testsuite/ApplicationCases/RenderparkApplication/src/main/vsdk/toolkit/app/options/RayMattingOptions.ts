import { ChoiceOption } from "@vitral/base/vsdk/toolkit/common/commandLineOptions/ChoiceOption";
import { CommandLineChoice } from "@vitral/base/vsdk/toolkit/common/commandLineOptions/CommandLineChoice";
import { CommandLineOptionGroup } from "@vitral/base/vsdk/toolkit/common/commandLineOptions/CommandLineOptionGroup";
import { IntegerOption } from "@vitral/base/vsdk/toolkit/common/commandLineOptions/IntegerOption";
import { RayMatterFilterType } from "rpk-base/dist/vsdk/toolkit/raycasting/simple/RayMatterFilterType";
import { RayMatterState } from "rpk-base/dist/vsdk/toolkit/raycasting/simple/RayMatterState";

/**
The options of --raytracing-method ray-matting
*/
export class RayMattingOptions extends CommandLineOptionGroup {
  private static readonly PIXEL_FILTERS: readonly CommandLineChoice[] = [
    new CommandLineChoice("box", RayMatterFilterType.BOX_FILTER, "Box filter"),
    new CommandLineChoice("tent", RayMatterFilterType.TENT_FILTER, "Tent filter"),
    new CommandLineChoice(
      "gaussian-sqrt2",
      RayMatterFilterType.GAUSS_FILTER,
      "Gaussian filter, standard deviation 1/sqrt(2)"),
    new CommandLineChoice("gaussian-half", RayMatterFilterType.GAUSS2_FILTER, "Gaussian filter, standard deviation 1/2"),
  ];

  private readonly samplesPerPixel: IntegerOption;
  private readonly pixelFilter: ChoiceOption;

  public constructor(raytracingMethod: ChoiceOption, rayMattingValue: number) {
    super("ray-matting", "Ray matting options");
    this.samplesPerPixel = new IntegerOption("ray-matting-samples-per-pixel", "N", "Samples of each pixel.", 8);
    this.pixelFilter = new ChoiceOption("ray-matting-pixel-filter", "FILTER", "Filter of the pixel samples.",
      RayMattingOptions.PIXEL_FILTERS, RayMatterFilterType.TENT_FILTER);
    this.samplesPerPixel.setMinimum(1);
    this.addOption(this.samplesPerPixel);
    this.addOption(this.pixelFilter);
    this.setRequirement(raytracingMethod, rayMattingValue);
  }

  public applyTo(state: RayMatterState): void {
    if (this.samplesPerPixel.isGiven()) {
      state.samplesPerPixel = this.samplesPerPixel.getValue();
    }
    if (this.pixelFilter.isGiven()) {
      state.filter = this.pixelFilter.getValue() as RayMatterFilterType;
    }
  }
}
