import { Cie } from "@vitral/base/vsdk/toolkit/common/color/Cie";
import { ColorRgb } from "@vitral/base/vsdk/toolkit/common/color/ColorRgb";
import { ToneMap } from "@vitral/base/vsdk/toolkit/common/color/toneMapping/ToneMap";
import { ToneMapAdaptationMethod } from "@vitral/base/vsdk/toolkit/common/color/toneMapping/ToneMapAdaptationMethod";
import { ToneMappingContext } from "@vitral/base/vsdk/toolkit/common/color/toneMapping/ToneMappingContext";
import { ChoiceOption } from "@vitral/base/vsdk/toolkit/common/commandLineOptions/ChoiceOption";
import { ColorRgbOption } from "@vitral/base/vsdk/toolkit/common/commandLineOptions/ColorRgbOption";
import { CommandLineChoice } from "@vitral/base/vsdk/toolkit/common/commandLineOptions/CommandLineChoice";
import { CommandLineOptionGroup } from "@vitral/base/vsdk/toolkit/common/commandLineOptions/CommandLineOptionGroup";
import { DoubleOption } from "@vitral/base/vsdk/toolkit/common/commandLineOptions/DoubleOption";
import { Vector2DdOption } from "@vitral/base/vsdk/toolkit/common/commandLineOptions/Vector2DdOption";
import { Vector2Dd } from "@vitral/base/vsdk/toolkit/mathCore/linealAlgebra/Vector2Dd";

/**
The tone map of the images and the color space of the display
*/
export class ToneMapOptions extends CommandLineOptionGroup {
  private static readonly TONE_MAPS: readonly CommandLineChoice[] = [
    new CommandLineChoice("lightness", 0, "Lightness mapping"),
    new CommandLineChoice("tumblin-rushmeier", 1, "Tumblin and Rushmeier's mapping"),
    new CommandLineChoice("ward", 2, "Ward's mapping"),
    new CommandLineChoice("revised-tumblin-rushmeier", 3, "Revised Tumblin and Rushmeier's mapping"),
    new CommandLineChoice("ferwerda", 4, "Ferwerda's mapping (partial)"),
  ];

  // The names of RpkApplication.selectToneMapByName, by choice value
  private static readonly TONE_MAP_CLASS_NAMES: readonly string[] = [
    "Lightness", "TumblinRushmeier", "Ward", "RevisedTR", "Ferwerda",
  ];

  private static readonly ADAPTATIONS: readonly CommandLineChoice[] = [
    new CommandLineChoice("none", ToneMapAdaptationMethod.TMA_NONE, "Keep --tone-map-world-adaptation-luminance"),
    new CommandLineChoice("average", ToneMapAdaptationMethod.TMA_AVERAGE, "Average luminance of the scene"),
    new CommandLineChoice("median", ToneMapAdaptationMethod.TMA_MEDIAN, "Median luminance of the scene"),
  ];

  private readonly toneMap: ChoiceOption;
  private readonly brightness: DoubleOption;
  private readonly adaptation: ChoiceOption;
  private readonly worldAdaptationLuminance: DoubleOption;
  private readonly maximumDisplayLuminance: DoubleOption;
  private readonly maximumDisplayContrast: DoubleOption;
  private readonly gamma: DoubleOption;
  private readonly gammaRgb: ColorRgbOption;
  private readonly red: Vector2DdOption;
  private readonly green: Vector2DdOption;
  private readonly blue: Vector2DdOption;
  private readonly white: Vector2DdOption;

  public constructor() {
    super("tone-map", "Tone mapping options");
    this.toneMap = new ChoiceOption("tone-map", "METHOD", "Tone mapping method.", ToneMapOptions.TONE_MAPS, 0);
    this.brightness = new DoubleOption("tone-map-brightness", "F",
      "Brightness adjustment: the radiance is scaled by 2 to the F.", 0.0);
    this.adaptation = new ChoiceOption("tone-map-adaptation", "METHOD", "Estimate of the world adaptation luminance.",
      ToneMapOptions.ADAPTATIONS, ToneMapAdaptationMethod.TMA_MEDIAN);
    this.worldAdaptationLuminance = new DoubleOption("tone-map-world-adaptation-luminance", "CD_M2",
      "World adaptation luminance, in cd/m^2.", 10.0);
    this.maximumDisplayLuminance = new DoubleOption("tone-map-max-display-luminance", "CD_M2",
      "Maximum luminance of the display, in cd/m^2.", 100.0);
    this.maximumDisplayContrast = new DoubleOption("tone-map-max-display-contrast", "F",
      "Maximum contrast of the display.", 50.0);
    this.gamma = new DoubleOption("tone-map-gamma", "GAMMA", "Gamma of the display, the same for the three channels.",
      1.7);
    this.gammaRgb = new ColorRgbOption("tone-map-gamma-rgb", "R G B",
      "Gamma of the display for each channel, in place of --tone-map-gamma.");
    this.red = new Vector2DdOption("color-space-red", "X Y", "CIE xy chromaticity of the red primary of the display.",
      new Vector2Dd(0.64, 0.33));
    this.green = new Vector2DdOption("color-space-green", "X Y",
      "CIE xy chromaticity of the green primary of the display.", new Vector2Dd(0.29, 0.6));
    this.blue = new Vector2DdOption("color-space-blue", "X Y",
      "CIE xy chromaticity of the blue primary of the display.", new Vector2Dd(0.15, 0.06));
    this.white = new Vector2DdOption("color-space-white", "X Y",
      "CIE xy chromaticity of the white point of the display.", new Vector2Dd(0.333333333333, 0.333333333333));
    this.addOption(this.toneMap);
    this.addOption(this.brightness);
    this.addOption(this.adaptation);
    this.addOption(this.worldAdaptationLuminance);
    this.addOption(this.maximumDisplayLuminance);
    this.addOption(this.maximumDisplayContrast);
    this.addOption(this.gamma);
    this.addOption(this.gammaRgb);
    this.addOption(this.red);
    this.addOption(this.green);
    this.addOption(this.blue);
    this.addOption(this.white);
  }

  /**
  The name of the tone map for `RpkApplication.selectToneMapByName`
  ("Lightness", "TumblinRushmeier", "Ward", "RevisedTR", "Ferwerda")
  */
  public getToneMapName(): string {
    return ToneMapOptions.TONE_MAP_CLASS_NAMES[this.toneMap.getValue()] ?? "Lightness";
  }

  /**
  Writes the options given into the context, and recomputes its gamma
  tables
  */
  public applyTo(context: ToneMappingContext, epsilon: number): void {
    if (this.brightness.isGiven()) {
      context.setBrightnessAdjust(this.brightness.getValue());
      context.setPowBrightnessAdjust(globalThis.Math.pow(2.0, context.getBrightnessAdjust()));
    }
    if (this.adaptation.isGiven()) {
      context.setStaticAdaptationMethod(this.adaptation.getValue() as ToneMapAdaptationMethod);
    }
    if (this.worldAdaptationLuminance.isGiven()) {
      context.setRealWorldAdaptionLuminance(this.worldAdaptationLuminance.getValue());
    }
    if (this.maximumDisplayLuminance.isGiven()) {
      context.setMaximumDisplayLuminance(this.maximumDisplayLuminance.getValue());
    }
    if (this.maximumDisplayContrast.isGiven()) {
      context.setMaximumDisplayContrast(this.maximumDisplayContrast.getValue());
    }
    if (this.gamma.isGiven()) {
      context.setGamma(new ColorRgb(this.gamma.getValue(), this.gamma.getValue(), this.gamma.getValue()));
    }
    if (this.gammaRgb.isGiven()) {
      context.setGamma(this.gammaRgb.getValue());
    }
    if (this.red.isGiven() || this.green.isGiven() || this.blue.isGiven() || this.white.isGiven()) {
      const c = context.getColorSpace();
      context.setColorSpace(new Cie(
        this.red.isGiven() ? this.red.getValue().x() : c.getRedX(),
        this.red.isGiven() ? this.red.getValue().y() : c.getRedY(),
        this.green.isGiven() ? this.green.getValue().x() : c.getGreenX(),
        this.green.isGiven() ? this.green.getValue().y() : c.getGreenY(),
        this.blue.isGiven() ? this.blue.getValue().x() : c.getBlueX(),
        this.blue.isGiven() ? this.blue.getValue().y() : c.getBlueY(),
        this.white.isGiven() ? this.white.getValue().x() : c.getWhiteX(),
        this.white.isGiven() ? this.white.getValue().y() : c.getWhiteY()));
    }
    ToneMap.recomputeGammaTables(context, context.getGamma(), epsilon);
  }
}
