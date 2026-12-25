#ifndef __TONE_MAPPING_CONTEXT__
#define __TONE_MAPPING_CONTEXT__

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/common/color/Cie.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/common/color/toneMapping/ToneMapAdaptationMethod.h"

class ToneMappingContext {
  public:
    // Gamma correction table
    // C++ port note: no in-class initializers for static members in the
    // legacy compilers: the integral constants are enumerators
    enum {
        GAMMA_TABLE_BITS = 12,
        GAMMA_TABLE_SIZE = (1 << 12) + 1
    };

  private:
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
    // Gamma correction tables for red, green and blue
    // C++ port note: each table in the heap, not a member array as in the
    // cpp port: the three tables (96 KB) exceed both a 64 KB segment and
    // the stack of the DOS programs (32 KB). Copies of the context get
    // tables of their own
    /// OWN: tables deleted in `ToneMappingContext::~ToneMappingContext`.
    double *gammaTab[3];

  public:
    ToneMappingContext(double epsilon);
    ToneMappingContext(const ToneMappingContext &other);
    ToneMappingContext &operator=(const ToneMappingContext &other);
    ~ToneMappingContext();

    // Conversion from radiance (COLOR type) to display RGB: monitor primary
    // colors and white point
    const Cie &getColorSpace() const { return colorSpace; }
    void setColorSpace(const Cie &inColorSpace) { colorSpace = inColorSpace; }

  private:
    Cie colorSpace;

    // C++ port note: no in-class initializers for static members in the
    // legacy compilers: the values are defined in ToneMappingContext.cpp
    static const double DEFAULT_GAMMA;
    static const double DEFAULT_TM_LWA;
    static const double DEFAULT_TM_LD_MAXIMUM;
    static const double DEFAULT_TM_C_MAXIMUM;

    void allocateGammaTables();
    void copyGammaTables(const ToneMappingContext &other);

  public:
    double getBrightnessAdjust() const { return brightnessAdjust; }
    void setBrightnessAdjust(double value) { brightnessAdjust = value; }
    double getPowBrightnessAdjust() const { return powBrightnessAdjust; }
    void setPowBrightnessAdjust(double value) { powBrightnessAdjust = value; }
    ToneMapAdaptationMethod getStaticAdaptationMethod() const { return staticAdaptationMethod; }
    void setStaticAdaptationMethod(ToneMapAdaptationMethod value) { staticAdaptationMethod = value; }
    double getRealWorldAdaptionLuminance() const { return realWorldAdaptionLuminance; }
    void setRealWorldAdaptionLuminance(double value) { realWorldAdaptionLuminance = value; }
    double getReferenceLuminance() const { return referenceLuminance; }
    void setReferenceLuminance(double value) { referenceLuminance = value; }
    double getMaximumDisplayLuminance() const { return maximumDisplayLuminance; }
    void setMaximumDisplayLuminance(double value) { maximumDisplayLuminance = value; }
    double getMaximumDisplayContrast() const { return maximumDisplayContrast; }
    void setMaximumDisplayContrast(double value) { maximumDisplayContrast = value; }
    const ColorRgb &getGamma() const { return gamma; }
    void setGamma(const ColorRgb &value) { gamma = value; }
    double getGammaTab(int channel, int index) const { return gammaTab[channel][index]; }
    void setGammaTab(int channel, int index, double value) { gammaTab[channel][index] = value; }
};

#endif
