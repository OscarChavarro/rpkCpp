#ifndef __MATERIAL_REGISTRY_CONTEXT__
#define __MATERIAL_REGISTRY_CONTEXT__

#include "java/lang/String.h"
#include "java/util/ArrayList.h"
#include "java/util/HashMap.h"
#include "vsdk/toolkit/io/context/MaterialContext.h"

/**
Named MGF material contexts. The registry owns every named context (created
by create(), deleted by reset() and by the destructor); the default and
unnamed contexts are values of the registry, and currentMaterialContext
points to one of them or to a named context (it never owns).
*/
class MaterialRegistryContext {
  private:
    java::HashMap<java::String, MaterialContext *> namedMaterials;
    java::ArrayList<MaterialContext *> ownedMaterials;

    void deleteNamedMaterials();
    static MaterialContext createDefaultMgfMaterialContext();

    // Not copyable: declared, not defined
    MaterialRegistryContext(const MaterialRegistryContext &);
    MaterialRegistryContext &operator=(const MaterialRegistryContext &);

  public:
    MaterialContext defaultMaterialContext;
    MaterialContext unNamedMaterialContext;
    MaterialContext *currentMaterialContext;

    MaterialRegistryContext();
    ~MaterialRegistryContext();

    // The named context, or null when none has that name
    MaterialContext *find(const java::String &name) const;

    // Creates and registers a new context for a name that find() does not know
    MaterialContext *create(const java::String &name);

    void reset();
};

#endif
