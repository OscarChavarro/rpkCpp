package vsdk.toolkit.app.options;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.material.RendererConfiguration;
import vsdk.toolkit.common.commandLineOptions.OptionBase;
import vsdk.toolkit.common.commandLineOptions.OptionGroup;
import vsdk.toolkit.common.commandLineOptions.OptionParser;
import vsdk.toolkit.common.commandLineOptions.TypedOption;

public final class OptionsGroupRender {
    private static int trueValue = 1;
    private static RendererConfiguration renderOptionsState = new RendererConfiguration();
    private static ColorRgb outlineColor = new ColorRgb();

    private static void flatOption(TypedOption.MutableValue<Integer> value) {
        renderOptionsState.setSmoothShading(false);
    }

    private static void noCullingOption(TypedOption.MutableValue<Integer> value) {
        renderOptionsState.setBackfaceCulling(false);
    }

    private static void outlinesOption(TypedOption.MutableValue<Integer> value) {
        renderOptionsState.setDrawOutlines(true);
    }

    private static void traceOption(TypedOption.MutableValue<Integer> value) {
        renderOptionsState.setTrace(true);
    }

    private static boolean parseColor3(
        int argc,
        String[] argv,
        TypedOption.MutableValue<ColorRgb> value)
    {
        if (argc < 3 || argv == null || argv[0] == null || argv[1] == null || argv[2] == null) {
            return false;
        }
        try {
            final double r = Double.parseDouble(argv[0]);
            final double g = Double.parseDouble(argv[1]);
            final double b = Double.parseDouble(argv[2]);
            value.value = new ColorRgb(r, g, b);
            return true;
        }
        catch (NumberFormatException e) {
            return false;
        }
    }

    public static void renderParseOptions(
        int[] argc,
        String[] argv,
        RendererConfiguration renderOptions)
    {
        TypedOption<Integer> flatOpt = new TypedOption<>(
            "-flat-shading",
            TypedOption.valueRef(trueValue),
            0,
            OptionsGroupRender::flatOption,
            null);
        TypedOption<Integer> raycastOpt = new TypedOption<>(
            "-raycast",
            TypedOption.valueRef(trueValue),
            0,
            OptionsGroupRender::traceOption,
            null);
        TypedOption<Integer> noCullingOpt = new TypedOption<>(
            "-no-culling",
            TypedOption.valueRef(trueValue),
            0,
            OptionsGroupRender::noCullingOption,
            null);
        TypedOption<Integer> outlinesOpt = new TypedOption<>(
            "-outlines",
            TypedOption.valueRef(trueValue),
            0,
            OptionsGroupRender::outlinesOption,
            null);
        TypedOption<ColorRgb> outlineColorOpt = new TypedOption<>(
            "-outline-color",
            TypedOption.valueRef(outlineColor),
            3,
            null,
            OptionsGroupRender::parseColor3);
        OptionBase[] renderingOptions = new OptionBase[] {
            TypedOption.REGISTER_OPTION(flatOpt, 5),
            TypedOption.REGISTER_OPTION(raycastOpt, 5),
            TypedOption.REGISTER_OPTION(noCullingOpt, 5),
            TypedOption.REGISTER_OPTION(outlinesOpt, 5),
            TypedOption.REGISTER_OPTION(outlineColorOpt, 10)
        };

        renderOptionsState.copyFrom(renderOptions);
        OptionGroup[] renderGroups = new OptionGroup[] {
            new OptionGroup("render", renderingOptions, 5)
        };
        OptionParser.parse(argc, argv, renderGroups, 1);

        renderOptions.copyFrom(renderOptionsState);
        renderOptions.setOutlineColor(outlineColor);
    }
}
