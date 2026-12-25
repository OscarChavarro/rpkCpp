#include "vsdk/toolkit/environment/geometry/element/RayHit.h"
#include "vsdk/toolkit/render/illumination/IndirectIlluminationQuery.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/GalerkinFaceLocator.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinBasis.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinElement.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinState.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/GalerkinIndirectIlluminationProvider.h"

GalerkinIndirectIlluminationProvider::GalerkinIndirectIlluminationProvider(
    const GalerkinState *inGalerkinStateRef,
    const GalerkinFaceLocator *inFaceLocatorRef):
    galerkinStateRef(inGalerkinStateRef),
    faceLocatorRef(inFaceLocatorRef)
{
}

GalerkinIndirectIlluminationProvider::~GalerkinIndirectIlluminationProvider() {
}

/**
The reflected part of a channel of the radiance over the reflectance of the
channel: E / pi for that channel, zero where the surface reflects nothing
*/
double
GalerkinIndirectIlluminationProvider::irradianceOverPi(const double radiance, const double emitted, const double reflectance) {
    return reflectance > 0.0 ? (radiance - emitted) / reflectance : 0.0;
}

ColorRgb
GalerkinIndirectIlluminationProvider::evaluateIrradiance(const IndirectIlluminationQuery &query) const {
    if ( galerkinStateRef == NULL || faceLocatorRef == NULL || query.getHit() == NULL
      || galerkinStateRef->getFaces() == NULL ) {
        return ColorRgb(0.0, 0.0, 0.0);
    }
    const int faceIndex = faceLocatorRef->locateFace(query);
    if ( faceIndex < 0 || faceIndex >= galerkinStateRef->getFaces()->getNumberOfFaces() ) {
        return ColorRgb(0.0, 0.0, 0.0);
    }
    /// BORROW: result of `GalerkinState::topLevelElementOrNull`; valid in this function; never
    /// deleted here.
    GalerkinElement *topLevelElementRef = galerkinStateRef->topLevelElementOrNull(faceIndex);
    if ( topLevelElementRef == NULL ) {
        return ColorRgb(0.0, 0.0, 0.0);
    }

    double u;
    double v;
    galerkinStateRef->getFaces()->getFace(faceIndex).uniformParameters(query.getHit()->getPoint(), &u, &v);
    /// BORROW: result of `GalerkinElement::regularLeafAtPoint`; valid in this function; never
    /// deleted here.
    const GalerkinElement *leafRef = topLevelElementRef->regularLeafAtPoint(&u, &v);
    const ColorRgb radiance = GalerkinBasis::radianceAtPoint(leafRef, leafRef->getRadiance(), u, v);
    const ColorRgb &emitted = topLevelElementRef->getEd();
    const ColorRgb &reflectance = topLevelElementRef->getRd();

    ColorRgb irradiance(
        irradianceOverPi(radiance.getR(), emitted.getR(), reflectance.getR()),
        irradianceOverPi(radiance.getG(), emitted.getG(), reflectance.getG()),
        irradianceOverPi(radiance.getB(), emitted.getB(), reflectance.getB()));
    if ( galerkinStateRef->getUseAmbientRadiance() ) {
        irradiance = irradiance.add(galerkinStateRef->getAmbientRadiance());
    }
    return irradiance;
}

IndirectIlluminationReflectance::Value
GalerkinIndirectIlluminationProvider::getReflectance() const {
    return IndirectIlluminationReflectance::DIFFUSE_REFLECTANCE;
}

BOOLEAN
GalerkinIndirectIlluminationProvider::includesDirectDiffuse() const {
    return TRUE;
}

const char *
GalerkinIndirectIlluminationProvider::getName() const {
    return "galerkinRadiosity";
}

IndirectIlluminationProvider *
GalerkinIndirectIlluminationProvider::copy() const {
    return new GalerkinIndirectIlluminationProvider(*this);
}
