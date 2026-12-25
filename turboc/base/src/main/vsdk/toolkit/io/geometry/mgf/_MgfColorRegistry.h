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
    /// ARENA: color of the `ownedColors` list; deleted in `deleteNamedColors`.
    HashMap<String, MgfColor *> namedColors;
    /// OWN: elements deleted in `_MgfColorRegistry::deleteNamedColors`.
    ArrayList<MgfColor *> ownedColors;
    /// OWN: deleted in `_MgfColorRegistry::~_MgfColorRegistry`.
    MgfColor *unNamedColor;
    /// ARENA: color of `ownedColors`, or `unNamedColor`; valid until `reset`; null after a failed
    /// lookup.
    MgfColor *currentColorRef;

    void deleteNamedColors();

    // Not copyable: declared, not defined
    _MgfColorRegistry(const _MgfColorRegistry &);
    _MgfColorRegistry &operator=(const _MgfColorRegistry &);

  public:
    _MgfColorRegistry();
    ~_MgfColorRegistry();

    // The named context, or null when none has that name
    /// ARENA (return): color of the `ownedColors` list, or null; valid until `reset`; never deleted
    /// by the caller.
    MgfColor *find(const String &name) const;

    // Creates and registers a new context for a name that find() does not know
    /// ARENA (return): new color of the `ownedColors` list; deleted by the registry; never deleted
    /// by the caller.
    MgfColor *create(const String &name);

    // The context the color entities change
    /// ARENA (return): color of the registry, or null; valid until `reset`; never deleted by the
    /// caller.
    MgfColor *getCurrentColor() const;
    /// ARENA: `colorRef`: color of this registry, or null; never deleted here.
    void setCurrent(MgfColor *colorRef);

    // The unnamed context, cleared to the default color, becomes the current one
    void selectUnnamed();

    void reset();
};

#endif
