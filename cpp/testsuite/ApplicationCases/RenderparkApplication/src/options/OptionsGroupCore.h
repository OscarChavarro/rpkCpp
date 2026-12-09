#ifndef __OPTIONS_GROUP_CORE__
#define __OPTIONS_GROUP_CORE__

#include "options/EnumBackgroundMode.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/options/RpkConfiguration.h"
#include "vsdk/toolkit/io/geometry/mgf/MgfReaderConfiguration.h"
#include "vsdk/toolkit/scene/Scene.h"
#include "vsdk/toolkit/common/color/toneMapping/ToneMappingContext.h"

class Background;

class OptionsGroupCore final {
  private:
    static constexpr int DEFAULT_NUMBER_OF_QUARTIC_DIVISIONS = 4;
    static constexpr bool DEFAULT_FORCE_ONE_SIDED = true;
    static const ColorRgb DEFAULT_BACKGROUND_COLOR;

    static int numberOfQuarterCircleDivisions;
    static int fileOptionsForceOneSidedSurfaces;
    static int outputImageWidth;
    static int outputImageHeight;
    static int glutDebugEnabled;
    static EnumBackgroundMode backgroundMode;
    static ColorRgb backgroundColor;
    static SceneAccelerationMethod sceneAccelerationMethod;

    static bool commandLineParseFloat(const char *text, double *value);
    static bool commandLineParseBackgroundColor(const char *rArg, const char *gArg, const char *bArg, ColorRgb *color);
    static void commandLineParseBackgroundOption(int *argc, char **argv);
    static char toLowerAscii(char c);
    static bool equalsIgnoreCase(const char *a, const char *b);
    static void mainForceOneSidedOption(int &value);
    static void mainMonochromeOption(int &value);
    static void setIntTrue(int &value);
    static void sceneAccelerationOption(char *&name);

  public:
    static void parse(
        int *argc,
        char **argv,
        MgfReaderConfiguration &sceneReading,
        Scene &scene,
        RpkConfiguration &renderOptions,
        ToneMappingContext &toneMapOptions,
        int &imageOutputWidth,
        int &imageOutputHeight,
        bool &glutDebugEnabled,
        char *toneMapNameOut,
        double epsilon);
    static Background *createBackground();

    static Background *commandLineCreateBackground();
    static void commandLineGeneralProgramParseOptions(
        int *argc,
        char **argv,
        bool *oneSidedSurfaces,
        int *conicSubDivisions,
        int *imageOutputWidth,
        int *imageOutputHeight,
        bool *glutDebugEnabledOut);
};

#endif
