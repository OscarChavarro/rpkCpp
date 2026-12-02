#include "vsdk/toolkit/material/PhongBidirectionalScatteringDistributionFunction.h"

#ifdef RAYTRACING_ENABLED
const PhongMaterial *
PhongBidirectionalScatteringDistributionFunction::mediumOf(const PhongBidirectionalScatteringDistributionFunction *bsdf) {
    return bsdf != nullptr ? bsdf->getMaterial() : nullptr;
}

#endif

PhongBidirectionalScatteringDistributionFunction::PhongBidirectionalScatteringDistributionFunction(
    const PhongMaterial *inMaterial):
    material(inMaterial)
{
}

PhongBidirectionalScatteringDistributionFunction::~PhongBidirectionalScatteringDistributionFunction() {
}

/**
Scattered power (diffuse/glossy/specular reflectance and/or transmittance) according to flags
*/
ColorRgb
PhongBidirectionalScatteringDistributionFunction::splitBsdfScatteredPower(const SurfaceShadingPoint &point, const int flags) const {
    return material->scatteredPower(
        flags, point.hasTextureCoordinate() ? &point.getTextureCoordinate() : nullptr);
}

bool
PhongBidirectionalScatteringDistributionFunction::splitBsdfIsTextured() const {
    return material->isTextured();
}

#ifdef RAYTRACING_ENABLED

RefractionIndex
PhongBidirectionalScatteringDistributionFunction::indexOfRefraction() const {
    return RefractionIndex(material->getRefractionIndex(), material->getRefractionIndexImaginary());
}

Vector3Dd
PhongBidirectionalScatteringDistributionFunction::sample(
    const SurfaceShadingPoint &point,
    const PhongBidirectionalScatteringDistributionFunction *inBsdf,
    const PhongBidirectionalScatteringDistributionFunction *outBsdf,
    const Vector3Dd *in,
    const int doRussianRoulette,
    const int flags,
    const double x1,
    const double x2,
    double *probabilityDensityFunction) const
{
    return material->scatteringSample(
        point, mediumOf(inBsdf), mediumOf(outBsdf), *in,
        doRussianRoulette != 0, flags, x1, x2, probabilityDensityFunction);
}

ColorRgb
PhongBidirectionalScatteringDistributionFunction::evaluate(
    const SurfaceShadingPoint &point,
    const PhongBidirectionalScatteringDistributionFunction *inBsdf,
    const PhongBidirectionalScatteringDistributionFunction *outBsdf,
    const Vector3Dd *in,
    const Vector3Dd *out,
    const int flags) const
{
    return material->scatteringEvaluate(
        point, mediumOf(inBsdf), mediumOf(outBsdf),
        *in, *out, flags);
}

void
PhongBidirectionalScatteringDistributionFunction::evaluateProbabilityDensityFunction(
    const SurfaceShadingPoint &point,
    const PhongBidirectionalScatteringDistributionFunction *inBsdf,
    const PhongBidirectionalScatteringDistributionFunction *outBsdf,
    const Vector3Dd *in,
    const Vector3Dd *out,
    const int flags,
    double *probabilityDensityFunction,
    double *probabilityDensityFunctionRR) const
{
    material->scatteringDensity(
        point, mediumOf(inBsdf), mediumOf(outBsdf),
        *in, *out, flags,
        probabilityDensityFunction, probabilityDensityFunctionRR);
}

ColorRgb
PhongBidirectionalScatteringDistributionFunction::bsdfEvalComponents(
    const SurfaceShadingPoint &point,
    const PhongBidirectionalScatteringDistributionFunction *inBsdf,
    const PhongBidirectionalScatteringDistributionFunction *outBsdf,
    const Vector3Dd *in,
    const Vector3Dd *out,
    const int flags,
    ColorRgb *colArray) const
{
    return material->scatteringEvaluateComponents(
        point, mediumOf(inBsdf), mediumOf(outBsdf),
        *in, *out, flags, colArray);
}

#endif
