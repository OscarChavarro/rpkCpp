#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/common/color/toneMapping/ToneMap.h"

ToneMap *ToneMap::activeToneMapRef = NULL;

ToneMap::ToneMap(): colorSpace() {
}

ToneMap::~ToneMap() {
    if ( activeToneMapRef == this ) {
        activeToneMapRef = NULL;
    }
}

/**
Takes the display color space of the context, then lets the concrete
operator compute its parameters
*/
void
ToneMap::init(const ToneMappingContext &toneMapOptions) {
    colorSpace = toneMapOptions.getColorSpace();
    initParameters(toneMapOptions);
}

int
ToneMap::gammaTableEntry(double x) {
    return (int)(x * (double)(1 << ToneMappingContext::GAMMA_TABLE_BITS));
}

ColorRgb
ToneMap::toneMappingGammaCorrection(const ColorRgb &rgb, const ToneMappingContext &toneMapOptions) {
    return ColorRgb(
        toneMapOptions.getGammaTab(0, gammaTableEntry((double)(rgb.getR()))),
        toneMapOptions.getGammaTab(1, gammaTableEntry((double)(rgb.getG()))),
        toneMapOptions.getGammaTab(2, gammaTableEntry((double)(rgb.getB()))));
}

ColorRgb
ToneMap::toneMapScaleForDisplay(const ColorRgb &radiance) {
    if ( activeToneMapRef == NULL ) {
        Logger::reportMessage("ToneMap", Logger::FATAL_ERROR, "ToneMap::toneMapScaleForDisplay", "No active tone map");
    }
    return activeToneMapRef->scaleForDisplay(radiance);
}

double
ToneMap::tmoCandelaLambert(double a) {
    return a * (double)(Math::PI) * 1e-4;
}

double
ToneMap::tmoLambertCandela(double a) {
    return a / ((double)(Math::PI) * 1e-4);
}

void
ToneMap::recomputeGammaTable(ToneMappingContext &toneMapOptions, int index, double gamma, double epsilon) {
    int i;
    if ( gamma <= epsilon ) {
        gamma = 1.0;
    }
    for ( i = 0; i <= (1 << ToneMappingContext::GAMMA_TABLE_BITS); i++ ) {
        toneMapOptions.setGammaTab(index, i,
            (double)(Math::pow((double)(i) / (double)(1 << ToneMappingContext::GAMMA_TABLE_BITS),
            1.0 / gamma)));
    }
}

/**
Recomputes gamma tables for the given gamma values for red, green and blue
*/
void
ToneMap::recomputeGammaTables(ToneMappingContext &toneMapOptions, ColorRgb gamma, double epsilon) {
    ToneMap::recomputeGammaTable(toneMapOptions, 0, gamma.getR(), epsilon);
    ToneMap::recomputeGammaTable(toneMapOptions, 1, gamma.getG(), epsilon);
    ToneMap::recomputeGammaTable(toneMapOptions, 2, gamma.getB(), epsilon);
}

void
ToneMap::setActiveToneMap(ToneMap *toneMapRef) {
    activeToneMapRef = toneMapRef;
}

ColorRgb
ToneMap::radianceToRgb(const ColorRgb &color, const ToneMappingContext &toneMapOptions) {
    const ColorRgb scaled = toneMapScaleForDisplay(color.multiply(toneMapOptions.getPowBrightnessAdjust()));
    const double r = scaled.getR();
    const double g = scaled.getG();
    const double b = scaled.getB();
    return ColorRgb(r < 0.0 ? 0.0 : (r > 1.0 ? 1.0 : r),
                    g < 0.0 ? 0.0 : (g > 1.0 ? 1.0 : g),
                    b < 0.0 ? 0.0 : (b > 1.0 ? 1.0 : b));
}
