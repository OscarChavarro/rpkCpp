#include "vsdk/toolkit/environment/geometry/element/RayHit.h"
#include "vsdk/toolkit/render/illumination/IndirectIlluminationQuery.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/GalerkinFaceLocator.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinBasis.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinElement.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinState.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/GalerkinIndirectIlluminationProvider.h"

GalerkinIndirectIlluminationProvider::GalerkinIndirectIlluminationProvider(
    const GalerkinState *inGalerkinState,
    const GalerkinFaceLocator *inFaceLocator):
    galerkinState(inGalerkinState),
    faceLocator(inFaceLocator)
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
    if ( galerkinState == NULL || faceLocator == NULL || query.getHit() == NULL
      || galerkinState->getFaces() == NULL ) {
        return ColorRgb(0.0, 0.0, 0.0);
    }
    const int faceIndex = faceLocator->locateFace(query);
    if ( faceIndex < 0 || faceIndex >= galerkinState->getFaces()->getNumberOfFaces() ) {
        return ColorRgb(0.0, 0.0, 0.0);
    }
    GalerkinElement *topLevelElement = galerkinState->topLevelElementOrNull(faceIndex);
    if ( topLevelElement == NULL ) {
        return ColorRgb(0.0, 0.0, 0.0);
    }

    double u;
    double v;
    galerkinState->getFaces()->getFace(faceIndex).uniformParameters(query.getHit()->point, &u, &v);
    const GalerkinElement *leaf = topLevelElement->regularLeafAtPoint(&u, &v);
    const ColorRgb radiance = GalerkinBasis::radianceAtPoint(leaf, leaf->getRadiance(), u, v);
    const ColorRgb &emitted = topLevelElement->getEd();
    const ColorRgb &reflectance = topLevelElement->getRd();

    ColorRgb irradiance(
        irradianceOverPi(radiance.getR(), emitted.getR(), reflectance.getR()),
        irradianceOverPi(radiance.getG(), emitted.getG(), reflectance.getG()),
        irradianceOverPi(radiance.getB(), emitted.getB(), reflectance.getB()));
    if ( galerkinState->useAmbientRadiance ) {
        irradiance = irradiance.add(galerkinState->ambientRadiance);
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
