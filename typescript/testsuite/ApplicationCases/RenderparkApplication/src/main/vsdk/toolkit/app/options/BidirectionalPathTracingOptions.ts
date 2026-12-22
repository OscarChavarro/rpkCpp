import { ChoiceOption } from "@vitral/base/vsdk/toolkit/common/commandLineOptions/ChoiceOption";
import { CommandLineOptionGroup } from "@vitral/base/vsdk/toolkit/common/commandLineOptions/CommandLineOptionGroup";
import { FlagOption } from "@vitral/base/vsdk/toolkit/common/commandLineOptions/FlagOption";
import { IntegerOption } from "@vitral/base/vsdk/toolkit/common/commandLineOptions/IntegerOption";
import { StringOption } from "@vitral/base/vsdk/toolkit/common/commandLineOptions/StringOption";
import { StringBuilder } from "@vitral/base/java/lang/StringBuilder";
import { BidirectionalPathRaytracerConfig } from "rpk-base/dist/vsdk/toolkit/raycasting/bidirectionalRaytracing/BidirectionalPathRaytracerConfig";
import { BidirectionalPathTracingState } from "rpk-base/dist/vsdk/toolkit/raycasting/bidirectionalRaytracing/BidirectionalPathTracingState";

/**
The options of --raytracing-method bidirectional-path-tracing
*/
export class BidirectionalPathTracingOptions extends CommandLineOptionGroup {
  private readonly samplesPerPixel: IntegerOption;
  private readonly progressive: FlagOption;
  private readonly maximumEyePathLength: IntegerOption;
  private readonly maximumLightPathLength: IntegerOption;
  private readonly maximumPathLength: IntegerOption;
  private readonly minimumPathLength: IntegerOption;
  private readonly lightImportance: FlagOption;
  private readonly regularExpressions: FlagOption;
  private readonly emitted: FlagOption;
  private readonly emittedExpression: StringOption;
  private readonly direct: FlagOption;
  private readonly directExpression: StringOption;
  private readonly indirect: FlagOption;
  private readonly indirectExpression: StringOption;

  public constructor(raytracingMethod: ChoiceOption, bidirectionalPathTracingValue: number) {
    super("bidirectional-path-tracing", "Bidirectional path tracing options");
    this.samplesPerPixel = new IntegerOption("bidirectional-path-tracing-samples-per-pixel", "N",
      "Samples of each pixel.", 1);
    this.progressive = new FlagOption("bidirectional-path-tracing-progressive", "Refine the image progressively.",
      true, true);
    this.maximumEyePathLength = new IntegerOption("bidirectional-path-tracing-max-eye-path-length", "N",
      "Maximum length of the eye paths.", 7);
    this.maximumLightPathLength = new IntegerOption("bidirectional-path-tracing-max-light-path-length", "N",
      "Maximum length of the light paths.", 7);
    this.maximumPathLength = new IntegerOption("bidirectional-path-tracing-max-path-length", "N",
      "Maximum length of the joined paths.", 7);
    this.minimumPathLength = new IntegerOption("bidirectional-path-tracing-min-path-length", "N",
      "Length of the paths before Russian roulette.", 2);
    this.lightImportance = new FlagOption("bidirectional-path-tracing-light-importance",
      "Sample the light sources by importance.", true, true);
    this.regularExpressions = new FlagOption("bidirectional-path-tracing-regular-expressions",
      "Select the paths by the regular expressions below.", false, false);
    this.emitted = new FlagOption("bidirectional-path-tracing-emitted", "Compute the emitted radiance of the paths "
      + "of --bidirectional-path-tracing-emitted-expression.", true, true);
    this.emittedExpression = new StringOption("bidirectional-path-tracing-emitted-expression", "E",
      "Regular expression of the paths of the emitted radiance.", "(LX)(X)*(EX)");
    this.direct = new FlagOption("bidirectional-path-tracing-direct", "Compute the direct radiance of the paths of "
      + "--bidirectional-path-tracing-direct-expression.", false, true);
    this.directExpression = new StringOption("bidirectional-path-tracing-direct-expression", "E",
      "Regular expression of the paths of the direct radiance.", "(LX)(G|S)(X)*(EX),(LX)(EX)");
    this.indirect = new FlagOption("bidirectional-path-tracing-indirect", "Compute the indirect radiance of the "
      + "paths of --bidirectional-path-tracing-indirect-expression.", false, true);
    this.indirectExpression = new StringOption("bidirectional-path-tracing-indirect-expression", "E",
      "Regular expression of the paths of the indirect radiance.", "(LX)(G|S)(X)*(EX),(LX)(EX)");
    this.samplesPerPixel.setMinimum(1);
    this.maximumEyePathLength.setMinimum(0);
    this.maximumLightPathLength.setMinimum(0);
    this.maximumPathLength.setMinimum(0);
    this.minimumPathLength.setMinimum(0);
    this.addOption(this.samplesPerPixel);
    this.addOption(this.progressive);
    this.addOption(this.maximumEyePathLength);
    this.addOption(this.maximumLightPathLength);
    this.addOption(this.maximumPathLength);
    this.addOption(this.minimumPathLength);
    this.addOption(this.lightImportance);
    this.addOption(this.regularExpressions);
    this.addOption(this.emitted);
    this.addOption(this.emittedExpression);
    this.addOption(this.direct);
    this.addOption(this.directExpression);
    this.addOption(this.indirect);
    this.addOption(this.indirectExpression);
    this.setRequirement(raytracingMethod, bidirectionalPathTracingValue);
  }

  /**
  @return empty when the regular expressions fit in the configuration;
  else the problem
  */
  public checkExpressions(): string {
    const expressions: StringOption[] = [this.emittedExpression, this.directExpression, this.indirectExpression];
    for (const expression of expressions) {
      if (expression.getValue().length >= BidirectionalPathRaytracerConfig.MAX_REGEXP_SIZE) {
        const message = new StringBuilder();
        message.append("--").append(expression.getName()).append(" is longer than ")
          .append(String(BidirectionalPathRaytracerConfig.MAX_REGEXP_SIZE - 1)).append(" characters");
        return message.toString();
      }
    }
    return "";
  }

  /**
  The expression of the option, when given, cut as the C++ char buffers
  of the configuration
  */
  private static copyExpression(current: string, option: StringOption): string {
    if (option.isGiven()) {
      return option.getValue().substring(0, BidirectionalPathRaytracerConfig.MAX_REGEXP_SIZE - 1);
    }
    return current;
  }

  public applyTo(state: BidirectionalPathTracingState): void {
    const config = state.baseConfig;
    if (this.samplesPerPixel.isGiven()) {
      config.samplesPerPixel = this.samplesPerPixel.getValue();
    }
    if (this.progressive.isGiven()) {
      config.progressiveTracing = this.progressive.getValue() ? 1 : 0;
    }
    if (this.maximumEyePathLength.isGiven()) {
      config.maximumEyePathDepth = this.maximumEyePathLength.getValue();
    }
    if (this.maximumLightPathLength.isGiven()) {
      config.maximumLightPathDepth = this.maximumLightPathLength.getValue();
    }
    if (this.maximumPathLength.isGiven()) {
      config.maximumPathDepth = this.maximumPathLength.getValue();
    }
    if (this.minimumPathLength.isGiven()) {
      config.minimumPathDepth = this.minimumPathLength.getValue();
    }
    if (this.lightImportance.isGiven()) {
      config.sampleImportantLights = this.lightImportance.getValue() ? 1 : 0;
    }
    if (this.regularExpressions.isGiven()) {
      config.useSpars = this.regularExpressions.getValue() ? 1 : 0;
    }
    if (this.emitted.isGiven()) {
      config.doLe = this.emitted.getValue() ? 1 : 0;
    }
    config.leRegExp = BidirectionalPathTracingOptions.copyExpression(config.leRegExp, this.emittedExpression);
    if (this.direct.isGiven()) {
      config.doLD = this.direct.getValue() ? 1 : 0;
    }
    config.ldRegExp = BidirectionalPathTracingOptions.copyExpression(config.ldRegExp, this.directExpression);
    if (this.indirect.isGiven()) {
      config.doLI = this.indirect.getValue() ? 1 : 0;
    }
    config.liRegExp = BidirectionalPathTracingOptions.copyExpression(config.liRegExp, this.indirectExpression);
  }
}
