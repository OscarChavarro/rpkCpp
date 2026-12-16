#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/io/geometry/mgf/MgfMaterialDefinition.h"

MgfMaterialDefinition::MgfMaterialDefinition(const String &inName, const MgfMaterial &inMaterial, BOOLEAN inSided):
    name(inName),
    material(inMaterial),
    sided(inSided)
{
}

const String &
MgfMaterialDefinition::getName() const {
    return name;
}

const MgfMaterial &
MgfMaterialDefinition::getMaterial() const {
    return material;
}

BOOLEAN
MgfMaterialDefinition::isSided() const {
    return sided;
}
