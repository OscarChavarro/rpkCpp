#include "vsdk/toolkit/material/PhongEmittanceDistributionFunction.h"

PhongEmitDistFunc::PhongEmitDistFunc(const PhongMaterial *inMaterial):
    material(inMaterial)
{
}

PhongEmitDistFunc::~PhongEmitDistFunc() {
}

ColorRgb
PhongEmitDistFunc::phongEmittance(const SurfaceShadingPoint * /*point*/, const int flags) const {
    return material->emittance(flags);
}

ColorRgb
PhongEmitDistFunc::phongEdfEval(
    const SurfaceShadingPoint *point,
    const Vector3Dd *out,
    const int flags,
    double *probabilityDensityFunction) const
{
    return material->emissionEvaluate(point, *out, flags, probabilityDensityFunction);
}

Vector3Dd
PhongEmitDistFunc::phongEdfSample(
    const SurfaceShadingPoint *point,
    const int flags,
    const double xi1,
    const double xi2,
    ColorRgb *selfEmittedRadiance,
    double *probabilityDensityFunction) const
{
    return material->emissionSample(
        point, flags, xi1, xi2, selfEmittedRadiance, probabilityDensityFunction);
}
