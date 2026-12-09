#ifndef __MGF_COLOR_REGISTRY__
#define __MGF_COLOR_REGISTRY__

#include "java/lang/String.h"
#include "java/util/ArrayList.h"
#include "java/util/HashMap.h"
#include "vsdk/toolkit/io/geometry/mgf/MgfColor.h"

/**
Named MGF colors (the color contexts of "c"). The registry owns every named context (created by
create(), deleted by reset() and by the destructor) and the unnamed one;
the current context is one of them, never owned through it.
*/
class _MgfColorRegistry {
  private:
    java::HashMap<java::String, MgfColor *> namedColors;
    java::ArrayList<MgfColor *> ownedColors;
    MgfColor *unNamedColor;
    MgfColor *currentColor;

    void deleteNamedColors();

    // Not copyable: declared, not defined
    _MgfColorRegistry(const _MgfColorRegistry &);
    _MgfColorRegistry &operator=(const _MgfColorRegistry &);

  public:
    _MgfColorRegistry();
    ~_MgfColorRegistry();

    // The named context, or null when none has that name
    MgfColor *find(const java::String &name) const;

    // Creates and registers a new context for a name that find() does not know
    MgfColor *create(const java::String &name);

    // The context the color entities change
    MgfColor *getCurrentColor() const;
    void setCurrent(MgfColor *color);

    // The unnamed context, cleared to the default color, becomes the current one
    void selectUnnamed();

    void reset();
};

#endif
