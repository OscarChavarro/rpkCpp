#ifndef __VERTEX_REGISTRY_CONTEXT__
#define __VERTEX_REGISTRY_CONTEXT__

#include "java/lang/String.h"
#include "java/util/ArrayList.h"
#include "java/util/HashMap.h"
#include "vsdk/toolkit/io/context/VertexContext.h"

/**
Named MGF vertex contexts. The registry owns every named context (created by
create(), deleted by reset() and by the destructor); find() returns them by
name. The default and unnamed contexts are values of the registry, and
currentVertex points to one of them or to a named context (it never owns).
*/
class VertexRegistryContext {
  private:
    java::HashMap<java::String, VertexContext *> namedVertices;
    java::ArrayList<VertexContext *> ownedVertices;

    void deleteNamedVertices();
    static const Vector3Dd ZERO_VECTOR;

    // Not copyable: declared, not defined
    VertexRegistryContext(const VertexRegistryContext &);
    VertexRegistryContext &operator=(const VertexRegistryContext &);

  public:
    VertexContext defaultVertexContext;
    VertexContext unNamedVertexContext;
    VertexContext *currentVertex;

    VertexRegistryContext();
    ~VertexRegistryContext();

    // The named context, or null when none has that name
    VertexContext *find(const java::String &name) const;

    // Creates and registers a new context for a name that find() does not know
    VertexContext *create(const java::String &name);

    void reset();
};

#endif
