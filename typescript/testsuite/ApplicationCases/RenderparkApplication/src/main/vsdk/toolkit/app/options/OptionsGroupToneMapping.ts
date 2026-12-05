import { String as JavaString } from "vitral/dist/java/lang/String";
import { Cie } from "vitral/dist/vsdk/toolkit/common/color/Cie";
import { ColorRgb } from "vitral/dist/vsdk/toolkit/common/color/ColorRgb";
import { Logger as VsdkLogger } from "vitral/dist/vsdk/toolkit/common/logging/Logger";
import { OptionBase } from "rpk-base/dist/vsdk/toolkit/common/commandLineOptions/OptionBase";
import { OptionGroup } from "rpk-base/dist/vsdk/toolkit/common/commandLineOptions/OptionGroup";
import { OptionParser } from "rpk-base/dist/vsdk/toolkit/common/commandLineOptions/OptionParser";
import { TypedOption } from "rpk-base/dist/vsdk/toolkit/common/commandLineOptions/TypedOption";
import { Vector3Dd } from "vitral/dist/vsdk/toolkit/common/linealAlgebra/Vector3Dd";
import { ToneMap } from "vitral/dist/vsdk/toolkit/common/color/toneMapping/ToneMap";
import { ToneMapAdaptationMethod } from "vitral/dist/vsdk/toolkit/common/color/toneMapping/ToneMapAdaptationMethod";
import { ToneMappingContext } from "vitral/dist/vsdk/toolkit/common/color/toneMapping/ToneMappingContext";
import { OptionTextUtils } from "./OptionTextUtils";

export class OptionsGroupToneMapping {
  private static readonly TONE_MAPPING_METHODS_STRING_LENGTH = 1000;

  private static toneMappingMethodsString = "";
  private static toneMapName: string[] | null = null;
  private static toneMapOptions: ToneMappingContext | null = null;

  private constructor() {
  }

  private static makeToneMappingMethodsString(): void {
    OptionsGroupToneMapping.toneMappingMethodsString =
      "-tonemapping <method>: Set tone mapping method\n"
      + "\tmethods: Lightness            Lightness Mapping (default)\n"
      + "\t         TumblinRushmeier     Tumblin/Rushmeier's Mapping\n"
      + "\t         Ward                 Ward's Mapping\n"
      + "\t         RevisedTR            Revised Tumblin/Rushmeier's Mapping\n"
      + "\t         Ferwerda             Partial Ferwerda's Mapping";

    if (OptionsGroupToneMapping.toneMappingMethodsString.length > OptionsGroupToneMapping.TONE_MAPPING_METHODS_STRING_LENGTH) {
      OptionsGroupToneMapping.toneMappingMethodsString =
        OptionsGroupToneMapping.toneMappingMethodsString.substring(0, OptionsGroupToneMapping.TONE_MAPPING_METHODS_STRING_LENGTH);
    }
  }

  private static toneMappingMethodOption(name: TypedOption.MutableValue<string | null>): void {
    if (OptionsGroupToneMapping.toneMapName !== null && OptionsGroupToneMapping.toneMapName.length > 0) {
      OptionsGroupToneMapping.toneMapName[0] = name.value ?? "";
    }
  }

  private static brightnessAdjustOption(_value: TypedOption.MutableValue<number>): void {
    if (OptionsGroupToneMapping.toneMapOptions === null) {
      VsdkLogger.reportMessage(null, VsdkLogger.FATAL_ERROR, "CommandLineToneMappingOptionsGroup::brightnessAdjustOption", "ToneMappingContext not set");
      return;
    }
    OptionsGroupToneMapping.toneMapOptions.powBrightnessAdjust = globalThis.Math.pow(
      2.0,
      OptionsGroupToneMapping.toneMapOptions.brightnessAdjust
    );
  }

  private static redChromaOption(value: TypedOption.MutableValue<Vector3Dd>): void {
    if (OptionsGroupToneMapping.toneMapOptions === null) {
      VsdkLogger.reportMessage(null, VsdkLogger.FATAL_ERROR, "CommandLineToneMappingOptionsGroup::redChromaOption", "ToneMappingContext not set");
      return;
    }
    const c = OptionsGroupToneMapping.toneMapOptions.getColorSpace();
    OptionsGroupToneMapping.toneMapOptions.setColorSpace(new Cie(
      value.value.x(), value.value.y(),
      c.getGreenX(), c.getGreenY(),
      c.getBlueX(), c.getBlueY(),
      c.getWhiteX(), c.getWhiteY()));
  }

  private static greenChromaOption(value: TypedOption.MutableValue<Vector3Dd>): void {
    if (OptionsGroupToneMapping.toneMapOptions === null) {
      VsdkLogger.reportMessage(null, VsdkLogger.FATAL_ERROR, "CommandLineToneMappingOptionsGroup::greenChromaOption", "ToneMappingContext not set");
      return;
    }
    const c = OptionsGroupToneMapping.toneMapOptions.getColorSpace();
    OptionsGroupToneMapping.toneMapOptions.setColorSpace(new Cie(
      c.getRedX(), c.getRedY(),
      value.value.x(), value.value.y(),
      c.getBlueX(), c.getBlueY(),
      c.getWhiteX(), c.getWhiteY()));
  }

  private static blueChromaOption(value: TypedOption.MutableValue<Vector3Dd>): void {
    if (OptionsGroupToneMapping.toneMapOptions === null) {
      VsdkLogger.reportMessage(null, VsdkLogger.FATAL_ERROR, "CommandLineToneMappingOptionsGroup::blueChromaOption", "ToneMappingContext not set");
      return;
    }
    const c = OptionsGroupToneMapping.toneMapOptions.getColorSpace();
    OptionsGroupToneMapping.toneMapOptions.setColorSpace(new Cie(
      c.getRedX(), c.getRedY(),
      c.getGreenX(), c.getGreenY(),
      value.value.x(), value.value.y(),
      c.getWhiteX(), c.getWhiteY()));
  }

  private static whiteChromaOption(value: TypedOption.MutableValue<Vector3Dd>): void {
    if (OptionsGroupToneMapping.toneMapOptions === null) {
      VsdkLogger.reportMessage(null, VsdkLogger.FATAL_ERROR, "CommandLineToneMappingOptionsGroup::whiteChromaOption", "ToneMappingContext not set");
      return;
    }
    const c = OptionsGroupToneMapping.toneMapOptions.getColorSpace();
    OptionsGroupToneMapping.toneMapOptions.setColorSpace(new Cie(
      c.getRedX(), c.getRedY(),
      c.getGreenX(), c.getGreenY(),
      c.getBlueX(), c.getBlueY(),
      value.value.x(), value.value.y()));
  }

  private static toneMappingCommandLineOptionDescAdaptMethodOption(name: TypedOption.MutableValue<string | null>): void {
    if (OptionsGroupToneMapping.toneMapOptions === null) {
      VsdkLogger.reportMessage(null, VsdkLogger.FATAL_ERROR, "CommandLineToneMappingOptionsGroup::toneMappingCommandLineOptionDescAdaptMethodOption", "ToneMappingContext not set");
      return;
    }
    const value = name.value ?? "";
    if (OptionTextUtils.equalsIgnoreCasePrefix(value, "none", 2)) {
      // Keeps the world adaptation luminance given with -lwa
      OptionsGroupToneMapping.toneMapOptions.staticAdaptationMethod = ToneMapAdaptationMethod.TMA_NONE;
    }
    else if (OptionTextUtils.equalsIgnoreCasePrefix(value, "average", 2)) {
      OptionsGroupToneMapping.toneMapOptions.staticAdaptationMethod = ToneMapAdaptationMethod.TMA_AVERAGE;
    }
    else if (OptionTextUtils.equalsIgnoreCasePrefix(value, "median", 2)) {
      OptionsGroupToneMapping.toneMapOptions.staticAdaptationMethod = ToneMapAdaptationMethod.TMA_MEDIAN;
    }
    else {
      VsdkLogger.reportMessage(null, VsdkLogger.ERROR, "", JavaString.format("Invalid adaptation estimate method '%s'", value).toString());
    }
  }

  private static gammaOption(gam: TypedOption.MutableValue<number>): void {
    if (OptionsGroupToneMapping.toneMapOptions === null) {
      VsdkLogger.reportMessage(null, VsdkLogger.FATAL_ERROR, "CommandLineToneMappingOptionsGroup::gammaOption", "ToneMappingContext not set");
      return;
    }
    OptionsGroupToneMapping.toneMapOptions.gamma = new ColorRgb(gam.value, gam.value, gam.value);
  }

  public static toneMapParseOptions(
    argc: number[],
    argv: string[],
    toneMapNameOut: string[],
    toneMapOptionsContext: ToneMappingContext,
    epsilon: number
  ): void {
    const toneMapMethodName = TypedOption.valueRef<string | null>(null);
    const adaptMethodName = TypedOption.valueRef<string | null>(null);
    const redChromaticityValue = new Vector3Dd(0.0, 0.0, 0.0);
    const greenChromaticityValue = new Vector3Dd(0.0, 0.0, 0.0);
    const blueChromaticityValue = new Vector3Dd(0.0, 0.0, 0.0);
    const whiteChromaticityValue = new Vector3Dd(0.0, 0.0, 0.0);
    const gammaScalar = TypedOption.valueRef<number>(toneMapOptionsContext.gamma.getR());

    const toneMappingOpt = new TypedOption<string | null>(
      "-tonemapping",
      toneMapMethodName,
      1,
      OptionsGroupToneMapping.toneMappingMethodOption,
      null
    );
    const brightnessAdjustOpt = new TypedOption<number>(
      "-brightness-adjust",
      TypedOption.reference(
        () => toneMapOptionsContext.brightnessAdjust,
        (v) => {
          toneMapOptionsContext.brightnessAdjust = v;
        }
      ),
      1,
      OptionsGroupToneMapping.brightnessAdjustOption,
      null
    );
    const adaptOpt = new TypedOption<string | null>(
      "-adapt",
      adaptMethodName,
      1,
      OptionsGroupToneMapping.toneMappingCommandLineOptionDescAdaptMethodOption,
      null
    );
    const lwaOpt = new TypedOption<number>(
      "-lwa",
      TypedOption.reference(
        () => toneMapOptionsContext.realWorldAdaptionLuminance,
        (v) => {
          toneMapOptionsContext.realWorldAdaptionLuminance = v;
        }
      ),
      1,
      null,
      null
    );
    const ldmaxOpt = new TypedOption<number>(
      "-ldmax",
      TypedOption.reference(
        () => toneMapOptionsContext.maximumDisplayLuminance,
        (v) => {
          toneMapOptionsContext.maximumDisplayLuminance = v;
        }
      ),
      1,
      null,
      null
    );
    const cmaxOpt = new TypedOption<number>(
      "-cmax",
      TypedOption.reference(
        () => toneMapOptionsContext.maximumDisplayContrast,
        (v) => {
          toneMapOptionsContext.maximumDisplayContrast = v;
        }
      ),
      1,
      null,
      null
    );
    const gammaOpt = new TypedOption<number>(
      "-gamma",
      gammaScalar,
      1,
      OptionsGroupToneMapping.gammaOption,
      null
    );
    const rgbGammaOpt = new TypedOption<ColorRgb>(
      "-rgbgamma",
      TypedOption.reference(
        () => toneMapOptionsContext.gamma,
        (v) => {
          toneMapOptionsContext.gamma = v;
        }
      ),
      3,
      null,
      OptionsGroupToneMapping.parseColor3
    );
    const redOpt = new TypedOption<Vector3Dd>(
      "-red",
      TypedOption.valueRef(redChromaticityValue),
      2,
      OptionsGroupToneMapping.redChromaOption,
      OptionsGroupToneMapping.parseCieXy
    );
    const greenOpt = new TypedOption<Vector3Dd>(
      "-green",
      TypedOption.valueRef(greenChromaticityValue),
      2,
      OptionsGroupToneMapping.greenChromaOption,
      OptionsGroupToneMapping.parseCieXy
    );
    const blueOpt = new TypedOption<Vector3Dd>(
      "-blue",
      TypedOption.valueRef(blueChromaticityValue),
      2,
      OptionsGroupToneMapping.blueChromaOption,
      OptionsGroupToneMapping.parseCieXy
    );
    const whiteOpt = new TypedOption<Vector3Dd>(
      "-white",
      TypedOption.valueRef(whiteChromaticityValue),
      2,
      OptionsGroupToneMapping.whiteChromaOption,
      OptionsGroupToneMapping.parseCieXy
    );
    const toneMappingOptions: OptionBase[] = [
      TypedOption.REGISTER_OPTION(toneMappingOpt, 4),
      TypedOption.REGISTER_OPTION(brightnessAdjustOpt, 4),
      TypedOption.REGISTER_OPTION(adaptOpt, 5),
      TypedOption.REGISTER_OPTION(lwaOpt, 3),
      TypedOption.REGISTER_OPTION(ldmaxOpt, 5),
      TypedOption.REGISTER_OPTION(cmaxOpt, 4),
      TypedOption.REGISTER_OPTION(gammaOpt, 4),
      TypedOption.REGISTER_OPTION(rgbGammaOpt, 4),
      TypedOption.REGISTER_OPTION(redOpt, 4),
      TypedOption.REGISTER_OPTION(greenOpt, 4),
      TypedOption.REGISTER_OPTION(blueOpt, 4),
      TypedOption.REGISTER_OPTION(whiteOpt, 4),
    ];

    OptionsGroupToneMapping.toneMapName = toneMapNameOut;
    OptionsGroupToneMapping.toneMapOptions = toneMapOptionsContext;
    OptionsGroupToneMapping.makeToneMappingMethodsString();
    const toneMappingGroups = [
      new OptionGroup("toneMapping", toneMappingOptions, 12),
    ];
    OptionParser.parse(argc, argv, toneMappingGroups, 1);
    ToneMap.recomputeGammaTables(toneMapOptionsContext, (OptionsGroupToneMapping.toneMapOptions as ToneMappingContext).gamma, epsilon);
    OptionsGroupToneMapping.toneMapOptions = null;
    OptionsGroupToneMapping.toneMapName = null;
  }

  private static parseColor3(
    argc: number,
    argv: string[] | null,
    value: TypedOption.MutableValue<ColorRgb>
  ): boolean {
    if (argc < 3 || argv === null || argv[0] === null || argv[1] === null || argv[2] === null) {
      return false;
    }
    const r = Number.parseFloat(argv[0]!);
    const g = Number.parseFloat(argv[1]!);
    const b = Number.parseFloat(argv[2]!);
    if (Number.isNaN(r) || Number.isNaN(g) || Number.isNaN(b)) {
      return false;
    }
    value.value = new ColorRgb(r, g, b);
    return true;
  }

  private static parseCieXy(
    argc: number,
    argv: string[] | null,
    value: TypedOption.MutableValue<Vector3Dd>
  ): boolean {
    if (argc < 2 || argv === null || argv[0] === null || argv[1] === null) {
      return false;
    }
    const x = Number.parseFloat(argv[0]!);
    const y = Number.parseFloat(argv[1]!);
    if (Number.isNaN(x) || Number.isNaN(y)) {
      return false;
    }
    value.value = value.value.withX(x);
    value.value = value.value.withY(y);
    value.value = value.value.withZ(0.0);
    return true;
  }
}
