#ifndef __OPTIONS_GROUP_RENDER__
#define __OPTIONS_GROUP_RENDER__

#include "vsdk/toolkit/material/RendererConfiguration.h"

class OptionsGroupRender{
  private:
    static int trueValue;
    static RenderOptions renderOptionsState;
    static ColorRgb outlineColor;

    static void flatOption(int &value);
    static void noCullingOption(int &value);
    static void outlinesOption(int &value);
    static void traceOption(int &value);
    static bool parseColor3(int argc, char **argv, ColorRgb &value);

  public:
    static void renderParseOptions( int *argc, char **argv, RenderOptions *renderOptions);
};

#endif
