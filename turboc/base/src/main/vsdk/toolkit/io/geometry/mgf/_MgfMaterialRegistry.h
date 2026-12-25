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
    /// ARENA: material of the `ownedMaterials` list; deleted in `deleteNamedMaterials`.
    HashMap<String, _MgfMaterialContext *> namedMaterials;
    /// OWN: elements deleted in `_MgfMaterialRegistry::deleteNamedMaterials`.
    ArrayList<_MgfMaterialContext *> ownedMaterials;

    void deleteNamedMaterials();

    // Not copyable: declared, not defined
    _MgfMaterialRegistry(const _MgfMaterialRegistry &);
    _MgfMaterialRegistry &operator=(const _MgfMaterialRegistry &);

    _MgfMaterialContext defaultMaterialContext;
    _MgfMaterialContext unNamedMaterialContext;
    /// ARENA: material of `ownedMaterials`, or the unnamed one of this object; valid until `reset`;
    /// may be null.
    _MgfMaterialContext *currentMaterialContextRef;

  public:

    _MgfMaterialRegistry();
    ~_MgfMaterialRegistry();

    // The named context, or null when none has that name
    /// ARENA (return): material of the `ownedMaterials` list, or null; valid until `reset`; never
    /// deleted by the caller.
    _MgfMaterialContext *find(const String &name) const;

    // Creates and registers a new context for a name that find() does not know
    /// ARENA (return): new material of the `ownedMaterials` list; deleted by the registry; never
    /// deleted by the caller.
    _MgfMaterialContext *create(const String &name);

    // The context the material entities change
    /// ARENA (return): material of the registry, or null; valid until `reset`; never deleted by the
    /// caller.
    _MgfMaterialContext *getCurrentMaterialContext() const;
    /// ARENA: `materialRef`: material of this registry, or null; never deleted here.
    void setCurrent(_MgfMaterialContext *materialRef);

    // The default material: a perfect two-sided black absorber
    const _MgfMaterialContext &getDefaultMaterialContext() const;

    // The unnamed context, cleared to the default material, becomes the current one
    /// ARENA (return): the unnamed material, an attribute of the registry; valid while it lives;
    /// never deleted by the caller.
    _MgfMaterialContext *selectUnnamed();

    void reset();
};

#endif
