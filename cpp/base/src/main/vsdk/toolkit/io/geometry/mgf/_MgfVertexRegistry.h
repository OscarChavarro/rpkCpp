#ifndef __MGF_VERTEX_REGISTRY__
#define __MGF_VERTEX_REGISTRY__

#include "java/lang/String.h"
#include "java/util/ArrayList.h"
#include "java/util/HashMap.h"
#include "vsdk/toolkit/io/geometry/mgf/_MgfVertexContext.h"

/**
Named MGF vertex contexts. The registry owns every named context (created by
create(), deleted by reset() and by the destructor); find() returns them by
name. The default and unnamed contexts are values of the registry, and
currentVertex points to one of them or to a named context (it never owns).
*/
class _MgfVertexRegistry {
  private:
    java::HashMap<java::String, _MgfVertexContext *> namedVertices;
    java::ArrayList<_MgfVertexContext *> ownedVertices;

    void deleteNamedVertices();

    // Not copyable: declared, not defined
    _MgfVertexRegistry(const _MgfVertexRegistry &);
    _MgfVertexRegistry &operator=(const _MgfVertexRegistry &);

    _MgfVertexContext defaultVertexContext;
    _MgfVertexContext unNamedVertexContext;
    _MgfVertexContext *currentVertex;

  public:

    _MgfVertexRegistry();
    ~_MgfVertexRegistry();

    // The named context, or null when none has that name
    _MgfVertexContext *find(const java::String &name) const;

    // Creates and registers a new context for a name that find() does not know
    _MgfVertexContext *create(const java::String &name);

    // The context the vertex entities change
    _MgfVertexContext *getCurrentVertex() const;
    void setCurrent(_MgfVertexContext *vertex);

    // The default vertex: the origin, with no normal
    const _MgfVertexContext &getDefaultVertexContext() const;

    // The unnamed context, cleared to the default vertex, becomes the current one
    _MgfVertexContext *selectUnnamed();

    void reset();
};

#endif
