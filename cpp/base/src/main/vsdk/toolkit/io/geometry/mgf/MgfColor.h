#ifndef __MGF_COLOR__
#define __MGF_COLOR__

#include "java/lang/Math.h"
#include "java/lang/String.h"
#include "java/util/ArrayList.h"

/**
An MGF color: the color context of the "c", "cxy", "cspec", "cct" and
"cmix" entities. It is given either as a CIE 1931 (x, y) chromaticity or as
a spectrum, sampled every 10 nm from 380 to 780 nm in fixed point (the
largest sample is NOMINAL_MAXIMUM_SAMPLE_VALUE), and it keeps the other
representations and its luminous efficacy once they are computed.
*/
class MgfColor {
  public:
    static constexpr int NUMBER_OF_SPECTRAL_SAMPLES = 41;
    static constexpr int MINIMUM_WAVE_LENGTH_NANOMETERS = 380;
    static constexpr int MAXIMUM_WAVE_LENGTH_NANOMETERS = 780;
    static constexpr int NOMINAL_MAXIMUM_SAMPLE_VALUE = 10000;

    // Representations set, and the one the color was given in
    static constexpr int SPECTRUM_IS_SET = 01;
    static constexpr int DEFINED_WITH_SPECTRUM = 02;
    static constexpr int XY_IS_SET = 04;
    static constexpr int DEFINED_WITH_XY = 010;
    static constexpr int EFFICACY_IS_SET = 020;

  private:
    // W-m^2
    static constexpr double C1_IN_WATT_SQUARE_METERS = 3.741832e-16;
    // m-K
    static constexpr double C2_IN_METER_KELVINS = 1.4388e-2;
    static const short DEFAULT_SAMPLES[NUMBER_OF_SPECTRAL_SAMPLES];
    static const short CIE_X_PRIMARY_SAMPLES[NUMBER_OF_SPECTRAL_SAMPLES];
    static const short CIE_Y_PRIMARY_SAMPLES[NUMBER_OF_SPECTRAL_SAMPLES];
    static const short CIE_Z_PRIMARY_SAMPLES[NUMBER_OF_SPECTRAL_SAMPLES];
    static const short CIE_X_OBSERVER_SAMPLES[NUMBER_OF_SPECTRAL_SAMPLES];
    static const short CIE_Y_OBSERVER_SAMPLES[NUMBER_OF_SPECTRAL_SAMPLES];
    static const short CIE_Z_OBSERVER_SAMPLES[NUMBER_OF_SPECTRAL_SAMPLES];
    static const MgfColor DEFAULT_COLOR;
    // Derived CIE 1931 primaries (imaginary)
    static const MgfColor CIE_X_PRIMARY;
    static const MgfColor CIE_Y_PRIMARY;
    static const MgfColor CIE_Z_PRIMARY;
    // CIE 1931 standard observer curves
    static const MgfColor CIE_X_OBSERVER;
    static const MgfColor CIE_Y_OBSERVER;
    static const MgfColor CIE_Z_OBSERVER;
    // CIE 1931 2 degree spectral locus, 360 to 699 nm every 1 nm (from
    // 699 nm on it stays at the last point); the line of purples closes it.
    // Source: CIE 018:2019, table 6, dataset CIE_cc_1931_2deg.csv,
    // DOI 10.25039/CIE.DS.mifmy4x4
    static constexpr int NUMBER_OF_LOCUS_POINTS = 340;
    static const double SPECTRAL_LOCUS_X[NUMBER_OF_LOCUS_POINTS];
    static const double SPECTRAL_LOCUS_Y[NUMBER_OF_LOCUS_POINTS];
    // The table's rounding and the chords between its points (0.00003)
    static constexpr double LOCUS_TOLERANCE = 1.0e-4;

    short flags;
    short samples[NUMBER_OF_SPECTRAL_SAMPLES];
    long sampleSum; // Straight sum of the samples
    double chromaticityX;
    double chromaticityY;
    double efficacyInLumensPerWatt; // Lumens / watt

    MgfColor(int inFlags, const short *inSamples, long inSampleSum, double inX, double inY, double inEfficacyInLumensPerWatt);

    static constexpr double waveLengthStepInNanometers();
    static constexpr double peakLumensPerWatt();
    static double blackBodyPeakWaveLengthInMeters(double temperatureInKelvin);
    static double blackBodySpectralRadiance(double waveLengthInMeters, double temperatureInKelvin);

  public:
    // Nothing set: fixColorRepresentation turns it into the default color
    MgfColor();

    // The color of a new MGF color context: white, (1/3, 1/3), a flat spectrum
    static const MgfColor &getDefault();

    int getFlags() const;
    double getChromaticityX() const;
    double getChromaticityY() const;
    double getEfficacyInLumensPerWatt() const;
    int getSample(int index) const;
    long getSampleSum() const;

    // "cxy": MGF_OK, or an error and the color unchanged. It only checks
    // the triangle x, y >= 0, x + y <= 1: see isInsideSpectralLocus
    int setChromaticity(double x, double y);
    // (x, y) is inside the curve of the visible spectrum, as "cxy" requires,
    // or within LOCUS_TOLERANCE of it
    static bool isInsideSpectralLocus(double x, double y);
    // "cspec": the samples are arguments[firstSample] to the last argument
    int setSpectrum(double minimumInNanometers, double maximumInNanometers, const java::ArrayList<java::String> &arguments, int firstSample, double epsilon);
    // "cct"
    int setBlackBodyTemperatureInKelvin(double temperatureInKelvin);
    // "cmix" step: this color becomes w1 of c1 and w2 of c2, computing the
    // representations they need (c1 may be this color)
    void mix(double w1, MgfColor *c1, double w2, MgfColor *c2);

    // Computes the representations in fl that are not set
    void fixColorRepresentation(int fl);
    // A copy with the representations in fl computed
    MgfColor withRepresentation(int fl) const;
};

#endif
