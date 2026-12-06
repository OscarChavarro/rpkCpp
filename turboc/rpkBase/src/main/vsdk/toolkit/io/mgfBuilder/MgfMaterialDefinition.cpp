#include "vsdk/toolkit/io/mgfBuilder/MgfMaterialDefinition.h"

MgfMaterialDefinition::MgfMaterialDefinition(
    const String &inName,
    const MgfMaterialLobe *inEmission,
    const MgfMaterialLobe *inReflection,
    const MgfMaterialLobe *inTransmission,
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
