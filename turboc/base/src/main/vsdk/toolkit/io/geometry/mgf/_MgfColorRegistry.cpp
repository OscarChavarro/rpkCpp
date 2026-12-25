#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/io/geometry/mgf/_MgfColorRegistry.h"

_MgfColorRegistry::_MgfColorRegistry():
    namedColors(),
    ownedColors(),
    unNamedColor(new MgfColor()),
    currentColorRef(unNamedColor)
{
    *unNamedColor = MgfColor::getDefault();
}

_MgfColorRegistry::~_MgfColorRegistry() {
    deleteNamedColors();
    if ( unNamedColor != NULL ) {
        delete unNamedColor;
        unNamedColor = NULL;
    }
    currentColorRef = NULL;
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
    /// BORROW: result of `HashMap::get`; valid in this function; never deleted here.
    MgfColor * const *foundRef = namedColors.get(name);
    return foundRef != NULL ? *foundRef : (MgfColor *)NULL;
}

MgfColor *
_MgfColorRegistry::create(const String &name) {
    /// OWN: handed to list `ownedColors`, handed to list `namedColors`, returned to the caller.
    MgfColor *color = new MgfColor();
    ownedColors.add(color);
    namedColors.put(name, color);
    return color;
}

MgfColor *
_MgfColorRegistry::getCurrentColor() const {
    return currentColorRef;
}

void
_MgfColorRegistry::setCurrent(MgfColor *colorRef) {
    currentColorRef = colorRef;
}

void
_MgfColorRegistry::selectUnnamed() {
    *unNamedColor = MgfColor::getDefault();
    currentColorRef = unNamedColor;
}

void
_MgfColorRegistry::reset() {
    *unNamedColor = MgfColor::getDefault();
    currentColorRef = unNamedColor;
    deleteNamedColors();
}
