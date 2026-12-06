#include "vsdk/toolkit/io/context/MaterialSelectionContext.h"

MaterialSelectionContext::MaterialSelectionContext():
    initialMaterial(nullptr),
    currentMaterial(nullptr),
    currentMaterialName(),
    materials(nullptr)
{
}

MaterialSelectionContext::~MaterialSelectionContext() {
    delete initialMaterial;
}

void
MaterialSelectionContext::setInitialMaterial(const java::String &name, bool sided) {
    delete initialMaterial;
    initialMaterial = new MgfMaterialDefinition(name, nullptr, nullptr, nullptr, 1.0, 0.0, sided);
    currentMaterial = initialMaterial;
}
