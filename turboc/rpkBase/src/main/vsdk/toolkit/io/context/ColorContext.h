#ifndef CONSTEXPR
#define CONSTEXPR const
#endif

#ifndef __COLOR_CONTEXT__
#define __COLOR_CONTEXT__

#include "java/lang/Math.h"
#include "java/lang/String.h"
#include "java/util/ArrayList.h"

enum {
    COLOR_MINIMUM_WAVE_LENGTH = 380,
    COLOR_MAXIMUM_WAVE_LENGTH = 780
};

enum {
    COLOR_SPECTRUM_IS_SET_FLAG = 01,
    CLR_DFND_WITH_SPCTR_FLAG = 02,
    COLOR_XY_IS_SET_FLAG = 04,
    COLOR_DEFINED_WITH_XY_FLAG = 010,
    COLOR_EFFICACY_FLAG = 020
};

class ColorContext {
  private:
    // W-m^2
    static const double C1;
    // m-K
    static const double C2;
    static ColorContext cie_xp;
    static ColorContext cie_yp;
    static ColorContext cie_zp;
    static ColorContext cie_xf;
    static ColorContext cie_yf;
    static ColorContext cie_zf;

    static double
    colorWaveLengthDeltaI();

    static double
    colorPeakLumensPerWatt();

    static double
    bBlm(double t);

    static double
    bBsp(double l, double t);

  public:
    enum{
        NUMBER_OF_SPECTRAL_SAMPLES = 41, // Number of spectral samples
        CLR_NOM_MAX_SMP_VAL = 10000
    };
    static const ColorContext DEFAULT_COLOR_CONTEXT;
    int clock; // Incremented each change
    short flags; // What's been set
    short straightSamples[NUMBER_OF_SPECTRAL_SAMPLES]; // Spectral samples, min wl to max
    long spectralStraightSum; // Straight sum of spectral values
    double cx; // Chromaticity X value
    double cy; // Chromaticity Y value
    double eff; // Efficacy (lumens / watt)

    int setBlackBodyTemperature(double tk);
    void fixColorRepresentation(int fl);
    // The samples are arguments[firstSample] to the last argument
    int setSpectrum(double wlMinimum, double wlMaximum, const ArrayList<String> &arguments, int firstSample, double epsilon);

    void
    mixColors(
        double w1,
        ColorContext *c1,
        double w2,
        ColorContext *c2);
};

inline double
ColorContext::colorWaveLengthDeltaI() {
    return ((double)(COLOR_MAXIMUM_WAVE_LENGTH - COLOR_MINIMUM_WAVE_LENGTH)) /
           ((double)(NUMBER_OF_SPECTRAL_SAMPLES - 1));
}

inline double
ColorContext::colorPeakLumensPerWatt() {
    return 683.0 / CLR_NOM_MAX_SMP_VAL;
}

inline double
ColorContext::bBlm(double t) {
    return C2 / 5.0 / t;
}

inline double
ColorContext::bBsp(double l, double t) {
    return C1 / (l * l * l * l * l * (Math::exp(C2 / (t * l)) - 1.0));
}

#endif
