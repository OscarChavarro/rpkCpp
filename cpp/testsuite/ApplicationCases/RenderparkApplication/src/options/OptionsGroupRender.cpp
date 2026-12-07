#include <cstdlib>

#include "vsdk/toolkit/common/commandLineOptions/OptionParser.h"
#include "vsdk/toolkit/common/commandLineOptions/TypedOption.h"
#include "options/OptionsGroupRender.h"

int OptionsGroupRender::trueValue = true;
RpkConfiguration OptionsGroupRender::renderOptionsState;
ColorRgb OptionsGroupRender::outlineColor;

void
OptionsGroupRender::flatOption(int & /*value*/) {
    renderOptionsState.getRendererConfiguration()->setShadingType(RendererConfiguration::SHADING_TYPE_FLAT);
}

void
OptionsGroupRender::noCullingOption(int & /*value*/) {
    renderOptionsState.setBackfaceCulling(false);
}

void
OptionsGroupRender::outlinesOption(int & /*value*/) {
    renderOptionsState.getRendererConfiguration()->setWires(true);
}

/**
-raycast is accepted for the existing scripts, and has no effect: it used to
set a "trace" display flag that nothing read.
*/
void
OptionsGroupRender::raycastOption(int & /*value*/) {
}

void
OptionsGroupRender::renderParseOptions(
        int *argc,
        char **argv,
        RpkConfiguration *renderOptions)
{
    TypedOption<int> flatOpt = {"-flat-shading", &trueValue, 0, OptionsGroupRender::flatOption, nullptr};
    TypedOption<int> raycastOpt = {"-raycast", &trueValue, 0, OptionsGroupRender::raycastOption, nullptr};
    TypedOption<int> noCullingOpt = {"-no-culling", &trueValue, 0, OptionsGroupRender::noCullingOption, nullptr};
    TypedOption<int> outlinesOpt = {"-outlines", &trueValue, 0, OptionsGroupRender::outlinesOption, nullptr};
    TypedOption<ColorRgb> outlineColorOpt = {"-outline-color", &outlineColor, 3, nullptr, OptionsGroupRender::parseColor3};
    OptionBase renderingOptions[] = {
        REGISTER_OPTION(int, flatOpt, 5),
        REGISTER_OPTION(int, raycastOpt, 5),
        REGISTER_OPTION(int, noCullingOpt, 5),
        REGISTER_OPTION(int, outlinesOpt, 5),
        REGISTER_OPTION(ColorRgb, outlineColorOpt, 10)
    };

    renderOptionsState = *renderOptions;
    OptionGroup renderGroups[] = {
        OptionGroup("render", renderingOptions, 5)
    };
    OptionParser<OptionBase>::parse(argc, argv, renderGroups, 1);

    *renderOptions = renderOptionsState;
    renderOptions->getRendererConfiguration()->setWireColor(outlineColor);
}

bool
OptionsGroupRender::parseColor3(int argc, char **argv, ColorRgb &value) {
    if ( argc < 3 || argv == nullptr || argv[0] == nullptr || argv[1] == nullptr || argv[2] == nullptr ) {
        return false;
    }
    char *endPointer = nullptr;
    const double r = strtod(argv[0], &endPointer);
    if ( endPointer == argv[0] || *endPointer != '\0' ) {
        return false;
    }
    const double g = strtod(argv[1], &endPointer);
    if ( endPointer == argv[1] || *endPointer != '\0' ) {
        return false;
    }
    const double b = strtod(argv[2], &endPointer);
    if ( endPointer == argv[2] || *endPointer != '\0' ) {
        return false;
    }
    value = ColorRgb(r, g, b);
    return true;
}
