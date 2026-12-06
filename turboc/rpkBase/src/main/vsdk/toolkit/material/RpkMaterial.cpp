#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/material/RpkMaterial.h"

RpkMaterial::RpkMaterial(
    const char *inName,
    const PhongLobe *emission,
    const bool hasBsdf,
    const PhongLobe *reflection,
    const PhongLobe *transmission,
    Texture *inTexture,
    const double refractionIndexReal,
    const double refractionIndexImaginary,
    const bool inSided):
    texture(inTexture),
    surfaceMaterial(NULL),
    edf(NULL),
    bsdf(NULL)
{
    surfaceMaterial = new PhongMaterial(
        inName, reflection, transmission, emission, texture, inSided, refractionIndexReal, refractionIndexImaginary);
    if ( emission != NULL ) {
        if ( !emission->getNonDiffuse().isBlack() ) {
            Logger::reportMessage("PhongEmittanceDistributionFunction", Logger::WARNING, "phongEdfCreate", "Non-diffuse light sources not yet implemented");
        }
        edf = new PhongEmitDistFunc(surfaceMaterial);
    }
    if ( hasBsdf ) {
        bsdf = new PhongBidirScattDistFunc(surfaceMaterial);
    }
}

RpkMaterial::~RpkMaterial() {
    delete bsdf;
    delete edf;
    delete surfaceMaterial;
    delete texture;
}
