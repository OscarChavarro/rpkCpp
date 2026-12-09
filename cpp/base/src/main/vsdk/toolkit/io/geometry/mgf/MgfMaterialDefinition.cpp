#include "vsdk/toolkit/io/geometry/mgf/MgfMaterialDefinition.h"

MgfMaterialDefinition::MgfMaterialDefinition(const java::String &inName, const MgfMaterial &inMaterial, bool inSided):
    name(inName),
    material(inMaterial),
    sided(inSided)
{
}

const java::String &
MgfMaterialDefinition::getName() const {
    return name;
}

const MgfMaterial &
MgfMaterialDefinition::getMaterial() const {
    return material;
}

bool
MgfMaterialDefinition::isSided() const {
    return sided;
}
