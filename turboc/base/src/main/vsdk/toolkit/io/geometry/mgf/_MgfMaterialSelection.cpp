#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/io/geometry/mgf/_MgfMaterialSelection.h"

_MgfMaterialSelection::_MgfMaterialSelection(const String &initialName, BOOLEAN initialSided):
    initialMaterial(new MgfMaterialDefinition(initialName, MgfMaterial(), initialSided)),
    currentMaterialRef(NULL),
    currentMaterialName(),
    definitions()
{
    currentMaterialRef = initialMaterial;
}

_MgfMaterialSelection::~_MgfMaterialSelection() {
    for ( long i = 0; i < definitions.size(); i++ ) {
        delete definitions.get(i);
    }
    delete initialMaterial;
}

const MgfMaterialDefinition *
_MgfMaterialSelection::getCurrentMaterial() const {
    return currentMaterialRef;
}

void
_MgfMaterialSelection::setCurrentMaterial(const MgfMaterialDefinition *materialRef) {
    currentMaterialRef = materialRef;
}

const String &
_MgfMaterialSelection::getCurrentMaterialName() const {
    return currentMaterialName;
}

void
_MgfMaterialSelection::setCurrentMaterialName(const String &name) {
    currentMaterialName = name;
}

int
_MgfMaterialSelection::addDefinition(MgfMaterialDefinition *definition) {
    definitions.add(definition);
    return (int)(definitions.size() - 1);
}

int
_MgfMaterialSelection::getNumberOfDefinitions() const {
    return (int)(definitions.size());
}

const MgfMaterialDefinition *
_MgfMaterialSelection::getDefinition(int index) const {
    return definitions.get(index);
}
