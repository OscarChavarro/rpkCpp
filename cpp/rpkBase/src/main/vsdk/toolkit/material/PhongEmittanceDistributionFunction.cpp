#include "vsdk/toolkit/material/PhongEmittanceDistributionFunction.h"

PhongEmittanceDistributionFunction::PhongEmittanceDistributionFunction(const PhongMaterial *inMaterial):
    material(inMaterial)
{
}

PhongEmittanceDistributionFunction::~PhongEmittanceDistributionFunction() {
}

ColorRgb
PhongEmittanceDistributionFunction::phongEmittance(const SurfaceShadingPoint * /*point*/, const int flags) const {
    return material->emittance(flags);
}

ColorRgb
PhongEmittanceDistributionFunction::phongEdfEval(
    const SurfaceShadingPoint *point,
    const Vector3Dd *out,
    const int flags,
    double *probabilityDensityFunction) const
{
    return material->emissionEvaluate(point, *out, flags, probabilityDensityFunction);
}

Vector3Dd
PhongEmittanceDistributionFunction::phongEdfSample(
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
