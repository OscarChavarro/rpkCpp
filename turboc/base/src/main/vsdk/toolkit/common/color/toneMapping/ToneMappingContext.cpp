#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/Math.h"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/common/color/toneMapping/ToneMappingContext.h"
#include "vsdk/toolkit/common/color/toneMapping/ToneMap.h"

const double ToneMappingContext::DEFAULT_GAMMA = 1.7;
const double ToneMappingContext::DEFAULT_TM_LWA = 10.0;
const double ToneMappingContext::DEFAULT_TM_LD_MAXIMUM = 100.0;
const double ToneMappingContext::DEFAULT_TM_C_MAXIMUM = 50.0;

// C++ port note: the scalars are zeroed explicitly (the value initialization
// of the cpp port), and the gamma tables are allocated zeroed before being
// computed
ToneMappingContext::ToneMappingContext(double epsilon):
    brightnessAdjust(0.0),
    powBrightnessAdjust(0.0),
    staticAdaptationMethod(TMA_NONE),
    realWorldAdaptionLuminance(0.0),
    referenceLuminance(0.0),
    maximumDisplayLuminance(0.0),
    maximumDisplayContrast(0.0),
    gamma(),
    // Monitor primaries and white point
    colorSpace(
        0.640, 0.330,
        0.290, 0.600,
        0.150, 0.060,
        0.333333333333, 0.333333333333)
{
    allocateGammaTables();

    brightnessAdjust = 0.0;
    powBrightnessAdjust = Math::pow(2.0, brightnessAdjust);

    staticAdaptationMethod = TMA_MEDIAN;
    realWorldAdaptionLuminance = DEFAULT_TM_LWA;
    maximumDisplayLuminance = DEFAULT_TM_LD_MAXIMUM;
    maximumDisplayContrast = DEFAULT_TM_C_MAXIMUM;

    gamma = ColorRgb(DEFAULT_GAMMA, DEFAULT_GAMMA, DEFAULT_GAMMA);
    ToneMap::recomputeGammaTables(*this, gamma, epsilon);
}

// C++ port note: the implicit copy constructor and assignment of the cpp
// port, with gamma tables of its own for the copy
ToneMappingContext::ToneMappingContext(const ToneMappingContext &other):
    brightnessAdjust(other.brightnessAdjust),
    powBrightnessAdjust(other.powBrightnessAdjust),
    staticAdaptationMethod(other.staticAdaptationMethod),
    realWorldAdaptionLuminance(other.realWorldAdaptionLuminance),
    referenceLuminance(other.referenceLuminance),
    maximumDisplayLuminance(other.maximumDisplayLuminance),
    maximumDisplayContrast(other.maximumDisplayContrast),
    gamma(other.gamma),
    colorSpace(other.colorSpace)
{
    allocateGammaTables();
    copyGammaTables(other);
}

ToneMappingContext &
ToneMappingContext::operator=(const ToneMappingContext &other) {
    if ( this != &other ) {
        brightnessAdjust = other.brightnessAdjust;
        powBrightnessAdjust = other.powBrightnessAdjust;
        staticAdaptationMethod = other.staticAdaptationMethod;
        realWorldAdaptionLuminance = other.realWorldAdaptionLuminance;
        referenceLuminance = other.referenceLuminance;
        maximumDisplayLuminance = other.maximumDisplayLuminance;
        maximumDisplayContrast = other.maximumDisplayContrast;
        gamma = other.gamma;
        copyGammaTables(other);
        colorSpace = other.colorSpace;
    }
    return *this;
}

ToneMappingContext::~ToneMappingContext() {
    int index;
    for ( index = 0; index < 3; index++ ) {
        delete[] gammaTab[index];
    }
}

void
ToneMappingContext::allocateGammaTables() {
    int index;
    int i;
    for ( index = 0; index < 3; index++ ) {
        gammaTab[index] = new double[GAMMA_TABLE_SIZE];
        // `new` returns NULL on Turbo C++ when the memory is exhausted
        if ( gammaTab[index] == NULL ) {
            Logger::reportMessage("ToneMappingContext", Logger::FATAL_ERROR, "allocateGammaTables", "Cannot allocate memory for the gamma tables");
            continue;
        }
        for ( i = 0; i < GAMMA_TABLE_SIZE; i++ ) {
            gammaTab[index][i] = 0.0;
        }
    }
}

void
ToneMappingContext::copyGammaTables(const ToneMappingContext &other) {
    int index;
    int i;
    for ( index = 0; index < 3; index++ ) {
        if ( gammaTab[index] == NULL || other.gammaTab[index] == NULL ) {
            continue;
        }
        for ( i = 0; i < GAMMA_TABLE_SIZE; i++ ) {
            gammaTab[index][i] = other.gammaTab[index][i];
        }
    }
}
