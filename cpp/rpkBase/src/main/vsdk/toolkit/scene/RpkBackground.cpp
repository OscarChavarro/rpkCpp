#include "vsdk/toolkit/scene/RpkBackground.h"

RpkBackground::RpkBackground():
    bkgPatch(nullptr)
{
}

RpkBackground::~RpkBackground() {
}

ColorRgb
RpkBackground::radiance(
    Vector3Dd * /*position*/,
    Vector3Dd * /*direction*/,
    double *probabilityDensityFunction) const
{
    if ( probabilityDensityFunction != nullptr ) {
        *probabilityDensityFunction = 0.0;
    }
    return ColorRgb(0.0, 0.0, 0.0);
}

Vector3Dd
RpkBackground::sample(
    Vector3Dd * /*position*/,
    double /*xi1*/,
    double /*xi2*/,
    ColorRgb *radianceValue,
    double *probabilityDensityFunction) const
{
    if ( radianceValue != nullptr ) {
        *radianceValue = ColorRgb(0.0, 0.0, 0.0);
    }
    if ( probabilityDensityFunction != nullptr ) {
        *probabilityDensityFunction = 0.0;
    }
    return Vector3Dd();
}

ColorRgb
RpkBackground::power(Vector3Dd * /*position*/) const {
    return ColorRgb(0.0, 0.0, 0.0);
}

ColorRgb
RpkBackground::backgroundPower(RpkBackground *bkg, Vector3Dd *position) {
    if ( !bkg ) {
        return ColorRgb(0.0, 0.0, 0.0);
    } else {
        return bkg->power(position);
    }
}

#ifdef RAYTRACING_ENABLED
ColorRgb
RpkBackground::backgroundRadiance(
        RpkBackground *bkg,
        Vector3Dd *position,
        Vector3Dd *direction,
        double *probabilityDensityFunction) {
    if ( !bkg ) {
        return ColorRgb(0.0, 0.0, 0.0);
    } else {
        return bkg->radiance(position, direction, probabilityDensityFunction);
    }
}
#endif
