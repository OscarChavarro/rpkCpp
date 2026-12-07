#ifndef __OPTIONS_GROUP_RENDER__
#define __OPTIONS_GROUP_RENDER__

#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/options/RpkConfiguration.h"

class OptionsGroupRender final {
  private:
    static int trueValue;
    static RpkConfiguration renderOptionsState;
    static ColorRgb outlineColor;

    static void flatOption(int &value);
    static void noCullingOption(int &value);
    static void outlinesOption(int &value);
    static void raycastOption(int &value);
    static bool parseColor3(int argc, char **argv, ColorRgb &value);

  public:
    static void renderParseOptions(
        int *argc,
        char **argv,
        RpkConfiguration *renderOptions);
};

#endif
