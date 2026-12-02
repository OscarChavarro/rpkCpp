#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/io/context/ColorRegistryContext.h"

ColorRegistryContext::ColorRegistryContext():
    namedColors(),
    ownedColors(),
    unNamedColorContext(new ColorContext()),
    currentColor(unNamedColorContext)
{
    *unNamedColorContext = ColorContext::DEFAULT_COLOR_CONTEXT;
}

ColorRegistryContext::~ColorRegistryContext() {
    deleteNamedColors();
    if ( unNamedColorContext != nullptr ) {
        delete unNamedColorContext;
        unNamedColorContext = nullptr;
    }
    currentColor = nullptr;
}

void
ColorRegistryContext::deleteNamedColors() {
    for ( long i = 0; i < ownedColors.size(); i++ ) {
        delete ownedColors.get(i);
    }
    ownedColors.clear();
    namedColors.clear();
}

ColorContext *
ColorRegistryContext::find(const java::String &name) const {
    ColorContext * const *found = namedColors.get(name);
    return found != nullptr ? *found : nullptr;
}

ColorContext *
ColorRegistryContext::create(const java::String &name) {
    ColorContext *color = new ColorContext();
    ownedColors.add(color);
    namedColors.put(name, color);
    return color;
}

void
ColorRegistryContext::reset() {
    *unNamedColorContext = ColorContext::DEFAULT_COLOR_CONTEXT;
    currentColor = unNamedColorContext;
    deleteNamedColors();
}
