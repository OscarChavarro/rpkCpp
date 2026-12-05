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
    if ( unNamedColorContext != NULL ) {
        delete unNamedColorContext;
        unNamedColorContext = NULL;
    }
    currentColor = NULL;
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
ColorRegistryContext::find(const String &name) const {
    ColorContext * const *found = namedColors.get(name);
    return found != NULL ? *found : NULL;
}

ColorContext *
ColorRegistryContext::create(const String &name) {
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
