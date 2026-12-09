#ifndef __MGF_MATERIAL_REGISTRY__
#define __MGF_MATERIAL_REGISTRY__

#include "java/lang/String.h"
#include "java/util/ArrayList.h"
#include "java/util/HashMap.h"
#include "vsdk/toolkit/io/geometry/mgf/_MgfMaterialContext.h"

/**
Named MGF material contexts. The registry owns every named context (created
by create(), deleted by reset() and by the destructor); the default and
unnamed contexts are values of the registry, and currentMaterialContext
points to one of them or to a named context (it never owns).
*/
class _MgfMaterialRegistry {
  private:
    java::HashMap<java::String, _MgfMaterialContext *> namedMaterials;
    java::ArrayList<_MgfMaterialContext *> ownedMaterials;

    void deleteNamedMaterials();

    // Not copyable: declared, not defined
    _MgfMaterialRegistry(const _MgfMaterialRegistry &);
    _MgfMaterialRegistry &operator=(const _MgfMaterialRegistry &);

    _MgfMaterialContext defaultMaterialContext;
    _MgfMaterialContext unNamedMaterialContext;
    _MgfMaterialContext *currentMaterialContext;

  public:

    _MgfMaterialRegistry();
    ~_MgfMaterialRegistry();

    // The named context, or null when none has that name
    _MgfMaterialContext *find(const java::String &name) const;

    // Creates and registers a new context for a name that find() does not know
    _MgfMaterialContext *create(const java::String &name);

    // The context the material entities change
    _MgfMaterialContext *getCurrentMaterialContext() const;
    void setCurrent(_MgfMaterialContext *material);

    // The default material: a perfect two-sided black absorber
    const _MgfMaterialContext &getDefaultMaterialContext() const;

    // The unnamed context, cleared to the default material, becomes the current one
    _MgfMaterialContext *selectUnnamed();

    void reset();
};

#endif
