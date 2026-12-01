#ifndef __TONE_MAPPING_CONTEXT__
#define __TONE_MAPPING_CONTEXT__

#include "vsdk/toolkit/common/color/Cie.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/common/color/toneMapping/ToneMapAdaptationMethod.h"

class ToneMappingContext {
  public:
    // Gamma correction table
    static constexpr int GAMMA_TABLE_BITS = 12;
    static constexpr int GAMMA_TABLE_SIZE = (1 << GAMMA_TABLE_BITS) + 1;

    // Fixed radiance rescaling before tone mapping
    double brightnessAdjust; // Brightness adjustment factor
    double powBrightnessAdjust; // pow(2, brightnessAdjust)

    // Variable / non-linear radiance rescaling parameters
    ToneMapAdaptationMethod staticAdaptationMethod;
    double realWorldAdaptionLuminance;
    double referenceLuminance; // Of the lightness operator (cd/m^2), estimated when the scene is built
    double maximumDisplayLuminance;
    double maximumDisplayContrast;

    // Display RGB mapping (corrects display non-linear response)
    ColorRgb gamma; // Gamma factors for red, green, blue
    double gammaTab[3][GAMMA_TABLE_SIZE]; // Gamma correction tables for red, green and blue

    ToneMappingContext(double epsilon);
    ~ToneMappingContext();

    // Conversion from radiance (COLOR type) to display RGB: monitor primary
    // colors and white point
    const Cie &getColorSpace() const { return colorSpace; }
    void setColorSpace(const Cie &inColorSpace) { colorSpace = inColorSpace; }

  private:
    Cie colorSpace;

    static constexpr double DEFAULT_GAMMA = 1.7;
    static constexpr double DEFAULT_TM_LWA = 10.0;
    static constexpr double DEFAULT_TM_LD_MAXIMUM = 100.0;
    static constexpr double DEFAULT_TM_C_MAXIMUM = 50.0;
};

#endif
