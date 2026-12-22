import { ChoiceOption } from "@vitral/base/vsdk/toolkit/common/commandLineOptions/ChoiceOption";
import { CommandLineChoice } from "@vitral/base/vsdk/toolkit/common/commandLineOptions/CommandLineChoice";
import { CommandLineOptionGroup } from "@vitral/base/vsdk/toolkit/common/commandLineOptions/CommandLineOptionGroup";
import { FlagOption } from "@vitral/base/vsdk/toolkit/common/commandLineOptions/FlagOption";
import { IntegerOption } from "@vitral/base/vsdk/toolkit/common/commandLineOptions/IntegerOption";
import { RayTracingLightMode } from "rpk-base/dist/vsdk/toolkit/raycasting/stochasticRaytracing/RayTracingLightMode";
import { RayTracingRadMode } from "rpk-base/dist/vsdk/toolkit/raycasting/stochasticRaytracing/RayTracingRadMode";
import { RayTracingSamplingMode } from "rpk-base/dist/vsdk/toolkit/raycasting/stochasticRaytracing/RayTracingSamplingMode";
import { StochasticRayTracingState } from "rpk-base/dist/vsdk/toolkit/raycasting/stochasticRaytracing/StochasticRayTracingState";

/**
The options of --raytracing-method stochastic-raytracing
*/
export class StochasticRaytracingOptions extends CommandLineOptionGroup {
  private static readonly RADIANCE_MODES: readonly CommandLineChoice[] = [
    new CommandLineChoice("none", RayTracingRadMode.STORED_NONE, "No stored radiance: pure stochastic raytracing"),
    new CommandLineChoice("direct", RayTracingRadMode.STORED_DIRECT, "Stored direct illumination and final gathers"),
    new CommandLineChoice(
      "indirect",
      RayTracingRadMode.STORED_INDIRECT,
      "Stored indirect illumination and final gathers"),
    new CommandLineChoice("photon-map", RayTracingRadMode.STORED_PHOTON_MAP, "Photon map radiance"),
  ];

  private static readonly LIGHT_MODES: readonly CommandLineChoice[] = [
    new CommandLineChoice("power", RayTracingLightMode.POWER_LIGHTS, "Light sources sampled by power"),
    new CommandLineChoice("important", RayTracingLightMode.IMPORTANT_LIGHTS, "Light sources sampled by importance"),
    new CommandLineChoice("all", RayTracingLightMode.ALL_LIGHTS, "Every light source"),
  ];

  private static readonly REFLECTION_SAMPLINGS: readonly CommandLineChoice[] = [
    new CommandLineChoice("bsdf", RayTracingSamplingMode.BRDF_SAMPLING, "Sampling by the BSDF"),
    new CommandLineChoice("classical", RayTracingSamplingMode.CLASSICAL_SAMPLING, "Classical raytracing"),
  ];

  private readonly samplesPerPixel: IntegerOption;
  private readonly progressive: FlagOption;
  private readonly radianceMode: ChoiceOption;
  private readonly lightSampling: FlagOption;
  private readonly lightMode: ChoiceOption;
  private readonly lightSamples: IntegerOption;
  private readonly scatterSamples: IntegerOption;
  private readonly firstDiffuseGlossy: FlagOption;
  private readonly firstDiffuseGlossySamples: IntegerOption;
  private readonly separateSpecular: FlagOption;
  private readonly reflectionSampling: ChoiceOption;
  private readonly minimumPathLength: IntegerOption;
  private readonly maximumPathLength: IntegerOption;
  private readonly directBackground: FlagOption;
  private readonly indirectBackground: FlagOption;

  public constructor(raytracingMethod: ChoiceOption, stochasticRaytracingValue: number) {
    super("stochastic-raytracing", "Stochastic raytracing options");
    this.samplesPerPixel = new IntegerOption("stochastic-raytracing-samples-per-pixel", "N", "Samples of each pixel.",
      1);
    this.progressive = new FlagOption("stochastic-raytracing-progressive", "Refine the image progressively.", true,
      true);
    this.radianceMode = new ChoiceOption("stochastic-raytracing-radiance-mode", "MODE", "Radiance stored by the "
      + "radiance method that the raytracer reads.", StochasticRaytracingOptions.RADIANCE_MODES,
      RayTracingRadMode.STORED_NONE);
    this.lightSampling = new FlagOption("stochastic-raytracing-light-sampling",
      "Sample the light sources (next event estimation).", true, true);
    this.lightMode = new ChoiceOption("stochastic-raytracing-light-mode", "MODE",
      "Light sources of the light sampling.", StochasticRaytracingOptions.LIGHT_MODES, RayTracingLightMode.ALL_LIGHTS);
    this.lightSamples = new IntegerOption("stochastic-raytracing-light-samples", "N", "Light samples of each hit.", 1);
    this.scatterSamples = new IntegerOption("stochastic-raytracing-scatter-samples", "N",
      "Scattered rays of each hit.", 1);
    this.firstDiffuseGlossy = new FlagOption("stochastic-raytracing-first-diffuse-glossy", "Take another number of "
      + "samples at the first diffuse or glossy hit.", false, true);
    this.firstDiffuseGlossySamples = new IntegerOption("stochastic-raytracing-first-diffuse-glossy-samples", "N",
      "Scattered rays of the first diffuse or glossy hit.", 36);
    this.separateSpecular = new FlagOption("stochastic-raytracing-separate-specular",
      "Sample the specular reflection apart.", false, true);
    this.reflectionSampling = new ChoiceOption("stochastic-raytracing-reflection-sampling", "MODE",
      "Sampling of the reflected rays.", StochasticRaytracingOptions.REFLECTION_SAMPLINGS,
      RayTracingSamplingMode.BRDF_SAMPLING);
    this.minimumPathLength = new IntegerOption("stochastic-raytracing-min-path-length", "N",
      "Length of the paths before Russian roulette.", 5);
    this.maximumPathLength = new IntegerOption("stochastic-raytracing-max-path-length", "N",
      "Maximum length of the paths.", 7);
    this.directBackground = new FlagOption("stochastic-raytracing-direct-background",
      "Add the background seen directly.", false, true);
    this.indirectBackground = new FlagOption("stochastic-raytracing-indirect-background",
      "Add the background seen after a reflection.", true, true);
    this.samplesPerPixel.setMinimum(1);
    this.lightSamples.setMinimum(1);
    this.scatterSamples.setMinimum(1);
    this.firstDiffuseGlossySamples.setMinimum(1);
    this.minimumPathLength.setMinimum(0);
    this.maximumPathLength.setMinimum(0);
    this.addOption(this.samplesPerPixel);
    this.addOption(this.progressive);
    this.addOption(this.radianceMode);
    this.addOption(this.lightSampling);
    this.addOption(this.lightMode);
    this.addOption(this.lightSamples);
    this.addOption(this.scatterSamples);
    this.addOption(this.firstDiffuseGlossy);
    this.addOption(this.firstDiffuseGlossySamples);
    this.addOption(this.separateSpecular);
    this.addOption(this.reflectionSampling);
    this.addOption(this.minimumPathLength);
    this.addOption(this.maximumPathLength);
    this.addOption(this.directBackground);
    this.addOption(this.indirectBackground);
    this.setRequirement(raytracingMethod, stochasticRaytracingValue);
  }

  public applyTo(state: StochasticRayTracingState): void {
    if (this.samplesPerPixel.isGiven()) {
      state.samplesPerPixel = this.samplesPerPixel.getValue();
    }
    if (this.progressive.isGiven()) {
      state.progressiveTracing = this.progressive.getValue() ? 1 : 0;
    }
    if (this.radianceMode.isGiven()) {
      state.radMode = this.radianceMode.getValue() as RayTracingRadMode;
    }
    if (this.lightSampling.isGiven()) {
      state.nextEvent = this.lightSampling.getValue() ? 1 : 0;
    }
    if (this.lightMode.isGiven()) {
      state.lightMode = this.lightMode.getValue() as RayTracingLightMode;
    }
    if (this.lightSamples.isGiven()) {
      state.nextEventSamples = this.lightSamples.getValue();
    }
    if (this.scatterSamples.isGiven()) {
      state.scatterSamples = this.scatterSamples.getValue();
    }
    if (this.firstDiffuseGlossy.isGiven()) {
      state.differentFirstDG = this.firstDiffuseGlossy.getValue() ? 1 : 0;
    }
    if (this.firstDiffuseGlossySamples.isGiven()) {
      state.firstDGSamples = this.firstDiffuseGlossySamples.getValue();
    }
    if (this.separateSpecular.isGiven()) {
      state.separateSpecular = this.separateSpecular.getValue() ? 1 : 0;
    }
    if (this.reflectionSampling.isGiven()) {
      state.reflectionSampling = this.reflectionSampling.getValue() as RayTracingSamplingMode;
    }
    if (this.minimumPathLength.isGiven()) {
      state.minPathDepth = this.minimumPathLength.getValue();
    }
    if (this.maximumPathLength.isGiven()) {
      state.maxPathDepth = this.maximumPathLength.getValue();
    }
    if (this.directBackground.isGiven()) {
      state.backgroundDirect = this.directBackground.getValue() ? 1 : 0;
    }
    if (this.indirectBackground.isGiven()) {
      state.backgroundIndirect = this.indirectBackground.getValue() ? 1 : 0;
    }
  }
}
