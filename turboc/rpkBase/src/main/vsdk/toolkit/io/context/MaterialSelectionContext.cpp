#include "vsdk/toolkit/io/context/MaterialSelectionContext.h"

MaterialSelectionContext::MaterialSelectionContext():
    initialMaterial(NULL),
    currentMaterial(NULL),
    currentMaterialName(),
    materials(NULL)
{
}

MaterialSelectionContext::~MaterialSelectionContext() {
    delete initialMaterial;
}

void
MaterialSelectionContext::setInitialMaterial(const String &name, bool sided) {
    delete initialMaterial;
    initialMaterial = new MgfMaterialDefinition(name, NULL, NULL, NULL, 1.0, 0.0, sided);
    currentMaterial = initialMaterial;
}
