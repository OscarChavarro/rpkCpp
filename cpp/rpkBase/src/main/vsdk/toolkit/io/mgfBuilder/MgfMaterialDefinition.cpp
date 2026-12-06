#include "vsdk/toolkit/io/mgfBuilder/MgfMaterialDefinition.h"

MgfMaterialDefinition::MgfMaterialDefinition(
    const java::String &inName,
    const PhongLobe *inEmission,
    const PhongLobe *inReflection,
    const PhongLobe *inTransmission,
    double inRefractionIndexReal,
    double inRefractionIndexImaginary,
    bool inSided):
    name(inName),
    emission(inEmission),
    reflection(inReflection),
    transmission(inTransmission),
    refractionIndexReal(inRefractionIndexReal),
    refractionIndexImaginary(inRefractionIndexImaginary),
    sided(inSided)
{
}

MgfMaterialDefinition::~MgfMaterialDefinition() {
    delete emission;
    delete reflection;
    delete transmission;
}
