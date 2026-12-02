#ifndef __PHONG_BIDIRECTIONAL_SCATTERING_DISTRIBUTION_FUNCTION__
#define __PHONG_BIDIRECTIONAL_SCATTERING_DISTRIBUTION_FUNCTION__

#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/environment/material/PhongMaterial.h"
#include "vsdk/toolkit/environment/material/SurfaceShadingPoint.h"
#include "vsdk/toolkit/material/RefractionIndex.h"

/**
RenderPark's view of the scattering of a material (its split BSDF: the
reflection, the transmission and the texture): the evaluation, sampling and
density functions the raytracers call, with RenderPark's argument types.
Every function replaces the media with their VITRAL materials and answers
through the VITRAL PhongMaterial; the scattering model itself lives in
VITRAL (plan step 2b). Component masks are ScatteringComponent's. The
material and the media are the ones of the RpkMaterials that own these views,
so a view identifies its material.

Read-only after construction; does not own the PhongMaterial.
*/
class PhongBidirectionalScatteringDistributionFunction {
  private:
    const PhongMaterial *material;

    static const PhongMaterial *mediumOf(const PhongBidirectionalScatteringDistributionFunction *bsdf);

  public:
    explicit PhongBidirectionalScatteringDistributionFunction(const PhongMaterial *inMaterial);
    virtual ~PhongBidirectionalScatteringDistributionFunction();

    const PhongMaterial *getMaterial() const;

    ColorRgb splitBsdfScatteredPower(const SurfaceShadingPoint &point, int flags) const;
    bool splitBsdfIsTextured() const;

#ifdef RAYTRACING_ENABLED
    RefractionIndex indexOfRefraction() const;

    Vector3Dd
    sample(
        const SurfaceShadingPoint &point,
        const PhongBidirectionalScatteringDistributionFunction *inBsdf,
        const PhongBidirectionalScatteringDistributionFunction *outBsdf,
        const Vector3Dd *in,
        int doRussianRoulette,
        int flags,
        double x1,
        double x2,
        double *probabilityDensityFunction) const;

    ColorRgb
    evaluate(
        const SurfaceShadingPoint &point,
        const PhongBidirectionalScatteringDistributionFunction *inBsdf,
        const PhongBidirectionalScatteringDistributionFunction *outBsdf,
        const Vector3Dd *in,
        const Vector3Dd *out,
        int flags) const;

    void
    evaluateProbabilityDensityFunction(
        const SurfaceShadingPoint &point,
        const PhongBidirectionalScatteringDistributionFunction *inBsdf,
        const PhongBidirectionalScatteringDistributionFunction *outBsdf,
        const Vector3Dd *in,
        const Vector3Dd *out,
        int flags,
        double *probabilityDensityFunction,
        double *probabilityDensityFunctionRR) const;

    ColorRgb
    bsdfEvalComponents(
        const SurfaceShadingPoint &point,
        const PhongBidirectionalScatteringDistributionFunction *inBsdf,
        const PhongBidirectionalScatteringDistributionFunction *outBsdf,
        const Vector3Dd *in,
        const Vector3Dd *out,
        int flags,
        ColorRgb *colArray) const;
#endif
};

inline const PhongMaterial *
PhongBidirectionalScatteringDistributionFunction::getMaterial() const {
    return material;
}

#endif
