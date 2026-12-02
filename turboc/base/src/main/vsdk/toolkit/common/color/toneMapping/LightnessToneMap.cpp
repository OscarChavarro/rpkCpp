#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/Math.h"
#include "java/util/Formatter.h"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/common/color/toneMapping/LightnessToneMap.h"

/**
References:

[CIE1976] CIE 1976 L*a*b* colour space, as given in CIE 15 Colorimetry and in
G. Wyszecki, W.S. Stiles. Color Science: Concepts and Methods, Quantitative
Data and Formulae, 2nd ed., Wiley, 1982.
The CIE 1976 lightness of a luminance Y against the reference white Y_n is
    L* = 116 (Y / Y_n)^(1/3) - 16    if Y / Y_n > 0.008856
    L* = 903.3 Y / Y_n               otherwise

No tone mapping publication is known for this operator: it comes from the
original RenderPark code and applies L* / 100 as the display value of the
largest colour channel, the reference white being the reference luminance of
the tone mapping context. That luminance is estimated when the scene is built
as 5.42 times the luminance of a white Lambertian surface under the average
direct irradiance of the scene; 5.42 is close to 1 / 0.1842, the relative
luminance of L* = 50, so such a surface maps to mid gray (L* = 50).
*/

// C++ port note: the scalars are zeroed explicitly (the value initialization
// of the cpp port)
LightnessToneMap::LightnessToneMap():
    context(NULL)
{
}

LightnessToneMap::~LightnessToneMap() {
}

void
LightnessToneMap::initParameters(const ToneMappingContext &toneMapOptions) {
    context = &toneMapOptions;
}

/**
Not available: the original RenderPark code has no world to display
luminance mapping for this operator either
*/
ColorRgb
LightnessToneMap::scaleForComputations(const ColorRgb &radiance) const {
    // C++ port note: String::format of the cpp port, through Formatter (the
    // same formatting)
    char message[256];
    Formatter::format(message, ((int)(sizeof(message))), "%s %d not yet implemented", __FILE__, __LINE__);
    Logger::reportMessage("LightnessToneMap", Logger::WARNING, "ScaleForComputations", String(message));
    return radiance;
}

/**
Scales the colour so that its largest channel becomes its lightness L* / 100,
which keeps the chromaticity
*/
ColorRgb
LightnessToneMap::scaleForDisplay(const ColorRgb &radiance) const {
    const double r = radiance.getR();
    const double g = radiance.getG();
    const double b = radiance.getB();
    const double max = r > g ? (r > b ? r : b) : (g > b ? g : b);
    if ( max < 1e-32 ) {
        return radiance;
    }

    // Multiply by WHITE EFFICACY to convert W/m^2sr to nits
    // (reference luminance is also in nits)
    const double scaleFactor = lightness(getColorSpace().getLuminousEfficacy() * max);
    if ( scaleFactor == 0.0 ) {
        return radiance;
    }

    return radiance.multiply(scaleFactor / max);
}

double
LightnessToneMap::lightness(double luminance) const {
    if ( context == NULL || context->referenceLuminance == 0.0 ) {
        return 0.0;
    }

    // [CIE1976] L* / 100 of Y / Y_n. The exponent is 0.33 instead of 1/3, as
    // in the original RenderPark code
    const double relativeLuminance = luminance / (double)(context->referenceLuminance);
    if ( relativeLuminance > 0.008856 ) {
        return 1.16 * Math::pow(relativeLuminance, 0.33) - 0.16;
    } else {
        return 9.033 * relativeLuminance;
    }
}
