#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/io/geometry/mgf/_MgfMaterialRegistry.h"

_MgfMaterialRegistry::_MgfMaterialRegistry():
    namedMaterials(),
    ownedMaterials(),
    defaultMaterialContext(MgfMaterial(), 1),
    unNamedMaterialContext(defaultMaterialContext),
    currentMaterialContext(&unNamedMaterialContext)
{
}

_MgfMaterialRegistry::~_MgfMaterialRegistry() {
    deleteNamedMaterials();
    currentMaterialContext = NULL;
}

void
_MgfMaterialRegistry::deleteNamedMaterials() {
    for ( long i = 0; i < ownedMaterials.size(); i++ ) {
        delete ownedMaterials.get(i);
    }
    ownedMaterials.clear();
    namedMaterials.clear();
}

_MgfMaterialContext *
_MgfMaterialRegistry::find(const String &name) const {
    _MgfMaterialContext * const *found = namedMaterials.get(name);
    return found != NULL ? *found : (_MgfMaterialContext *)NULL;
}

_MgfMaterialContext *
_MgfMaterialRegistry::create(const String &name) {
    _MgfMaterialContext *material = new _MgfMaterialContext();
    ownedMaterials.add(material);
    namedMaterials.put(name, material);
    return material;
}

_MgfMaterialContext *
_MgfMaterialRegistry::getCurrentMaterialContext() const {
    return currentMaterialContext;
}

void
_MgfMaterialRegistry::setCurrent(_MgfMaterialContext *material) {
    currentMaterialContext = material;
}

const _MgfMaterialContext &
_MgfMaterialRegistry::getDefaultMaterialContext() const {
    return defaultMaterialContext;
}

_MgfMaterialContext *
_MgfMaterialRegistry::selectUnnamed() {
    unNamedMaterialContext = defaultMaterialContext;
    currentMaterialContext = &unNamedMaterialContext;
    return currentMaterialContext;
}

void
_MgfMaterialRegistry::reset() {
    unNamedMaterialContext = defaultMaterialContext;
    currentMaterialContext = &unNamedMaterialContext;
    deleteNamedMaterials();
}
