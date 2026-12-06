#ifndef __COLOR_REGISTRY_CONTEXT__
#define __COLOR_REGISTRY_CONTEXT__

#include "java/lang/String.h"
#include "java/util/ArrayList.h"
#include "java/util/HashMap.h"
#include "vsdk/toolkit/io/context/ColorContext.h"

/**
Named MGF color contexts. The registry owns every named context (created by
create(), deleted by reset() and by the destructor) and the unnamed one;
currentColor points to one of them and never owns.
*/
class ColorRegistryContext {
  private:
    java::HashMap<java::String, ColorContext *> namedColors;
    java::ArrayList<ColorContext *> ownedColors;

    void deleteNamedColors();

    // Not copyable: declared, not defined
    ColorRegistryContext(const ColorRegistryContext &);
    ColorRegistryContext &operator=(const ColorRegistryContext &);

  public:
    ColorContext *unNamedColorContext;
    ColorContext *currentColor;

    ColorRegistryContext();
    ~ColorRegistryContext();

    // The named context, or null when none has that name
    ColorContext *find(const java::String &name) const;

    // Creates and registers a new context for a name that find() does not know
    ColorContext *create(const java::String &name);

    void reset();
};

#endif
