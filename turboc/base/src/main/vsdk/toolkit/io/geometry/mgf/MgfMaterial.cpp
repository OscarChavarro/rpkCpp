#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/io/geometry/mgf/MgfMaterial.h"

MgfMaterial::MgfMaterial():
    sided(FALSE),
    refractionIndexReal(1.0),
    refractionIndexImaginary(0.0),
    diffuseReflection(),
    diffuseTransmission(),
    diffuseEmission(),
    specularReflection(),
    specularTransmission()
{
}

BOOLEAN
MgfMaterial::isSided() const {
    return sided;
}

void
MgfMaterial::setSided(BOOLEAN value) {
    sided = value;
}

double
MgfMaterial::getRefractionIndexReal() const {
    return refractionIndexReal;
}

double
MgfMaterial::getRefractionIndexImaginary() const {
    return refractionIndexImaginary;
}

void
MgfMaterial::setRefractionIndex(double real, double imaginary) {
    refractionIndexReal = real;
    refractionIndexImaginary = imaginary;
}

const MgfMaterialComponent &
MgfMaterial::getDiffuseReflection() const {
    return diffuseReflection;
}

void
MgfMaterial::setDiffuseReflection(const MgfMaterialComponent &value) {
    diffuseReflection = value;
}

const MgfMaterialComponent &
MgfMaterial::getDiffuseTransmission() const {
    return diffuseTransmission;
}

void
MgfMaterial::setDiffuseTransmission(const MgfMaterialComponent &value) {
    diffuseTransmission = value;
}

const MgfMaterialComponent &
MgfMaterial::getDiffuseEmission() const {
    return diffuseEmission;
}

void
MgfMaterial::setDiffuseEmission(const MgfMaterialComponent &value) {
    diffuseEmission = value;
}

const MgfMaterialComponent &
MgfMaterial::getSpecularReflection() const {
    return specularReflection;
}

void
MgfMaterial::setSpecularReflection(const MgfMaterialComponent &value) {
    specularReflection = value;
}

const MgfMaterialComponent &
MgfMaterial::getSpecularTransmission() const {
    return specularTransmission;
}

void
MgfMaterial::setSpecularTransmission(const MgfMaterialComponent &value) {
    specularTransmission = value;
}
