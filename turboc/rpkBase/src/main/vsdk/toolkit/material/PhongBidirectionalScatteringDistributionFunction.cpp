#include "vsdk/toolkit/material/PhongBidirectionalScatteringDistributionFunction.h"

#ifdef RAYTRACING_ENABLED
const PhongMaterial *
PhongBidirScattDistFunc::mediumOf(const PhongBidirScattDistFunc *bsdf) {
    return bsdf != NULL ? bsdf->getMaterial() : NULL;
}

#endif

PhongBidirScattDistFunc::PhongBidirScattDistFunc(
    const PhongMaterial *inMaterial):
    material(inMaterial)
{
}

PhongBidirScattDistFunc::~PhongBidirScattDistFunc() {
}

/**
Scattered power (diffuse/glossy/specular reflectance and/or transmittance) according to flags
*/
ColorRgb
PhongBidirScattDistFunc::splitBsdfScatteredPower(const SurfaceShadingPoint &point, const int flags) const {
    return material->scatteredPower(
        flags, point.hasTextureCoordinate() ? &point.getTextureCoordinate() : NULL);
}

bool
PhongBidirScattDistFunc::splitBsdfIsTextured() const {
    return material->isTextured();
}

#ifdef RAYTRACING_ENABLED

RefractionIndex
PhongBidirScattDistFunc::indexOfRefraction() const {
    return RefractionIndex(material->getRefractionIndex(), material->getRefractionIndexImaginary());
}

Vector3Dd
PhongBidirScattDistFunc::sample(
    const SurfaceShadingPoint &point,
    const PhongBidirScattDistFunc *inBsdf,
    const PhongBidirScattDistFunc *outBsdf,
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
PhongBidirScattDistFunc::evaluate(
    const SurfaceShadingPoint &point,
    const PhongBidirScattDistFunc *inBsdf,
    const PhongBidirScattDistFunc *outBsdf,
    const Vector3Dd *in,
    const Vector3Dd *out,
    const int flags) const
{
    return material->scatteringEvaluate(
        point, mediumOf(inBsdf), mediumOf(outBsdf),
        *in, *out, flags);
}

void
PhongBidirScattDistFunc::evalProbDensFunc(
    const SurfaceShadingPoint &point,
    const PhongBidirScattDistFunc *inBsdf,
    const PhongBidirScattDistFunc *outBsdf,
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
PhongBidirScattDistFunc::bsdfEvalComponents(
    const SurfaceShadingPoint &point,
    const PhongBidirScattDistFunc *inBsdf,
    const PhongBidirScattDistFunc *outBsdf,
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
