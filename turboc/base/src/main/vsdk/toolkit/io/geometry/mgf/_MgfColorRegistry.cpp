#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/io/geometry/mgf/_MgfColorRegistry.h"

_MgfColorRegistry::_MgfColorRegistry():
    namedColors(),
    ownedColors(),
    unNamedColor(new MgfColor()),
    currentColor(unNamedColor)
{
    *unNamedColor = MgfColor::getDefault();
}

_MgfColorRegistry::~_MgfColorRegistry() {
    deleteNamedColors();
    if ( unNamedColor != NULL ) {
        delete unNamedColor;
        unNamedColor = NULL;
    }
    currentColor = NULL;
}

void
_MgfColorRegistry::deleteNamedColors() {
    for ( long i = 0; i < ownedColors.size(); i++ ) {
        delete ownedColors.get(i);
    }
    ownedColors.clear();
    namedColors.clear();
}

MgfColor *
_MgfColorRegistry::find(const String &name) const {
    MgfColor * const *found = namedColors.get(name);
    return found != NULL ? *found : (MgfColor *)NULL;
}

MgfColor *
_MgfColorRegistry::create(const String &name) {
    MgfColor *color = new MgfColor();
    ownedColors.add(color);
    namedColors.put(name, color);
    return color;
}

MgfColor *
_MgfColorRegistry::getCurrentColor() const {
    return currentColor;
}

void
_MgfColorRegistry::setCurrent(MgfColor *color) {
    currentColor = color;
}

void
_MgfColorRegistry::selectUnnamed() {
    *unNamedColor = MgfColor::getDefault();
    currentColor = unNamedColor;
}

void
_MgfColorRegistry::reset() {
    *unNamedColor = MgfColor::getDefault();
    currentColor = unNamedColor;
    deleteNamedColors();
}
