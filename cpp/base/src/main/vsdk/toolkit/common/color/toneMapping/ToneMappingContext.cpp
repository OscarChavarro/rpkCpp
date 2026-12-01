#include "java/lang/Math.h"
#include "vsdk/toolkit/common/color/toneMapping/ToneMappingContext.h"
#include "vsdk/toolkit/common/color/toneMapping/ToneMap.h"

ToneMappingContext::ToneMappingContext(double epsilon):
    brightnessAdjust(),
    powBrightnessAdjust(),
    staticAdaptationMethod(),
    realWorldAdaptionLuminance(),
    referenceLuminance(),
    maximumDisplayLuminance(),
    maximumDisplayContrast(),
    gamma(),
    gammaTab(),
    // Monitor primaries and white point
    colorSpace(
        0.640, 0.330,
        0.290, 0.600,
        0.150, 0.060,
        0.333333333333, 0.333333333333)
{
    brightnessAdjust = 0.0;
    powBrightnessAdjust = java::Math::pow(2.0, brightnessAdjust);

    staticAdaptationMethod = ToneMapAdaptationMethod::TMA_MEDIAN;
    realWorldAdaptionLuminance = DEFAULT_TM_LWA;
    maximumDisplayLuminance = DEFAULT_TM_LD_MAXIMUM;
    maximumDisplayContrast = DEFAULT_TM_C_MAXIMUM;

    gamma = ColorRgb(DEFAULT_GAMMA, DEFAULT_GAMMA, DEFAULT_GAMMA);
    ToneMap::recomputeGammaTables(*this, gamma, epsilon);
}

ToneMappingContext::~ToneMappingContext() {
}
