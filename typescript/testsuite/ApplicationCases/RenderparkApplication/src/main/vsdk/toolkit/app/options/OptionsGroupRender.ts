import { ColorRgb } from "vitral/dist/vsdk/toolkit/common/color/ColorRgb";
import { RendererConfiguration } from "vitral/dist/vsdk/toolkit/environment/material/RendererConfiguration";
import { ColorRgbMutable } from "rpk-base/dist/vsdk/toolkit/common/color/ColorRgbMutable";
import { RpkConfiguration } from "rpk-base/dist/vsdk/toolkit/options/RpkConfiguration";
import { OptionBase } from "rpk-base/dist/vsdk/toolkit/common/commandLineOptions/OptionBase";
import { OptionGroup } from "rpk-base/dist/vsdk/toolkit/common/commandLineOptions/OptionGroup";
import { OptionParser } from "rpk-base/dist/vsdk/toolkit/common/commandLineOptions/OptionParser";
import { TypedOption } from "rpk-base/dist/vsdk/toolkit/common/commandLineOptions/TypedOption";

export class OptionsGroupRender {
  private static trueValue = 1;
  private static renderOptionsState = new RpkConfiguration();
  private static outlineColor = new ColorRgbMutable();

  private constructor() {
  }

  private static flatOption(_value: TypedOption.MutableValue<number>): void {
    OptionsGroupRender.renderOptionsState.getRendererConfiguration().setShadingType(RendererConfiguration.SHADING_TYPE_FLAT);
  }

  private static noCullingOption(_value: TypedOption.MutableValue<number>): void {
    OptionsGroupRender.renderOptionsState.setBackfaceCulling(false);
  }

  private static outlinesOption(_value: TypedOption.MutableValue<number>): void {
    OptionsGroupRender.renderOptionsState.getRendererConfiguration().setWires(true);
  }

  /**
  -raycast is accepted for the existing scripts, and has no effect: it used to
  set a "trace" display flag that nothing read.
  */
  private static raycastOption(_value: TypedOption.MutableValue<number>): void {
  }

  private static parseColor3(
    argc: number,
    argv: string[] | null,
    value: TypedOption.MutableValue<ColorRgbMutable>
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
    value.value.r = r;
    value.value.g = g;
    value.value.b = b;
    return true;
  }

  /**
  TypeScript stands for the C++ copy assignment of RpkConfiguration: the
  VITRAL configuration is copied whole, then RenderPark's own options that
  can change (cluster color and line width keep their defaults)
  */
  private static copyFrom(source: RpkConfiguration | null, target: RpkConfiguration | null): void {
    if (source === null || target === null) {
      return;
    }

    target.getRendererConfiguration().clone(source.getRendererConfiguration());
    target.setBackfaceCulling(source.isBackfaceCulling());
    target.setDrawClusters(source.isDrawClusters());
    target.setRenderRayTracedImage(source.isRenderRayTracedImage());
  }

  public static renderParseOptions(argc: number[], argv: string[], renderOptions: RpkConfiguration): void {
    const flatOpt = new TypedOption<number>(
      "-flat-shading",
      TypedOption.valueRef(OptionsGroupRender.trueValue),
      0,
      OptionsGroupRender.flatOption,
      null
    );
    const raycastOpt = new TypedOption<number>(
      "-raycast",
      TypedOption.valueRef(OptionsGroupRender.trueValue),
      0,
      OptionsGroupRender.raycastOption,
      null
    );
    const noCullingOpt = new TypedOption<number>(
      "-no-culling",
      TypedOption.valueRef(OptionsGroupRender.trueValue),
      0,
      OptionsGroupRender.noCullingOption,
      null
    );
    const outlinesOpt = new TypedOption<number>(
      "-outlines",
      TypedOption.valueRef(OptionsGroupRender.trueValue),
      0,
      OptionsGroupRender.outlinesOption,
      null
    );
    const outlineColorOpt = new TypedOption<ColorRgbMutable>(
      "-outline-color",
      TypedOption.valueRef(OptionsGroupRender.outlineColor),
      3,
      null,
      OptionsGroupRender.parseColor3
    );
    const renderingOptions: OptionBase[] = [
      TypedOption.REGISTER_OPTION(flatOpt, 5),
      TypedOption.REGISTER_OPTION(raycastOpt, 5),
      TypedOption.REGISTER_OPTION(noCullingOpt, 5),
      TypedOption.REGISTER_OPTION(outlinesOpt, 5),
      TypedOption.REGISTER_OPTION(outlineColorOpt, 10),
    ];

    OptionsGroupRender.copyFrom(renderOptions, OptionsGroupRender.renderOptionsState);
    const renderGroups = [
      new OptionGroup("render", renderingOptions, 5),
    ];
    OptionParser.parse(argc, argv, renderGroups, 1);

    OptionsGroupRender.copyFrom(OptionsGroupRender.renderOptionsState, renderOptions);
    const outlineColor = OptionsGroupRender.outlineColor;
    renderOptions.getRendererConfiguration().setWireColor(new ColorRgb(outlineColor.r, outlineColor.g, outlineColor.b));
  }
}
