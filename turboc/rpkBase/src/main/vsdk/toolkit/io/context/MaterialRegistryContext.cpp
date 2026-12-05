#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/io/context/MaterialRegistryContext.h"

MaterialContext
MaterialRegistryContext::createDefaultMgfMaterialContext() {
    MaterialContext context;
    context.clock = 1;
    context.sided = false;
    context.nr = 1.0;
    context.ni = 0.0;
    context.rd = 0.0;
    context.rd_c = ColorContext::DEFAULT_COLOR_CONTEXT;
    context.td = 0.0;
    context.td_c = ColorContext::DEFAULT_COLOR_CONTEXT;
    context.ed = 0.0;
    context.ed_c = ColorContext::DEFAULT_COLOR_CONTEXT;
    context.rs = 0.0;
    context.rs_c = ColorContext::DEFAULT_COLOR_CONTEXT;
    context.rs_a = 0.0;
    context.ts = 0.0;
    context.ts_c = ColorContext::DEFAULT_COLOR_CONTEXT;
    context.ts_a = 0.0;
    return context;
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
    currentMaterialContext = NULL;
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
MaterialRegistryContext::find(const String &name) const {
    MaterialContext * const *found = namedMaterials.get(name);
    return found != NULL ? *found : NULL;
}

MaterialContext *
MaterialRegistryContext::create(const String &name) {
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
