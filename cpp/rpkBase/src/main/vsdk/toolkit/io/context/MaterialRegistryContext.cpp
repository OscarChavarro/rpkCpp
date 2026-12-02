#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/io/context/MaterialRegistryContext.h"

MaterialContext
MaterialRegistryContext::createDefaultMgfMaterialContext() {
    return {
        1,
        false,
        1.0,
        0.0,
        0.0,
        ColorContext::DEFAULT_COLOR_CONTEXT,
        0.0,
        ColorContext::DEFAULT_COLOR_CONTEXT,
        0.0,
        ColorContext::DEFAULT_COLOR_CONTEXT,
        0.0,
        ColorContext::DEFAULT_COLOR_CONTEXT,
        0.0,
        0.0,
        ColorContext::DEFAULT_COLOR_CONTEXT,
        0.0
    };
}

MaterialRegistryContext::MaterialRegistryContext():
    namedMaterials(),
    ownedMaterials(),
    defaultMaterialContext(MaterialRegistryContext::createDefaultMgfMaterialContext()),
    unNamedMaterialContext(defaultMaterialContext),
    currentMaterialContext(&unNamedMaterialContext)
{
}

MaterialRegistryContext::~MaterialRegistryContext() {
    deleteNamedMaterials();
    currentMaterialContext = nullptr;
}

void
MaterialRegistryContext::deleteNamedMaterials() {
    for ( long i = 0; i < ownedMaterials.size(); i++ ) {
        delete ownedMaterials.get(i);
    }
    ownedMaterials.clear();
    namedMaterials.clear();
}

MaterialContext *
MaterialRegistryContext::find(const java::String &name) const {
    MaterialContext * const *found = namedMaterials.get(name);
    return found != nullptr ? *found : nullptr;
}

MaterialContext *
MaterialRegistryContext::create(const java::String &name) {
    MaterialContext *material = new MaterialContext();
    ownedMaterials.add(material);
    namedMaterials.put(name, material);
    return material;
}

void
MaterialRegistryContext::reset() {
    unNamedMaterialContext = defaultMaterialContext;
    currentMaterialContext = &unNamedMaterialContext;
    deleteNamedMaterials();
}
