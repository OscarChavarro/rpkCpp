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
    /// ARENA: vertex of the `ownedVertices` list; deleted in `deleteNamedVertices`.
    HashMap<String, _MgfVertexContext *> namedVertices;
    /// OWN: elements deleted in `_MgfVertexRegistry::deleteNamedVertices`.
    ArrayList<_MgfVertexContext *> ownedVertices;

    void deleteNamedVertices();

    // Not copyable: declared, not defined
    _MgfVertexRegistry(const _MgfVertexRegistry &);
    _MgfVertexRegistry &operator=(const _MgfVertexRegistry &);

    _MgfVertexContext defaultVertexContext;
    _MgfVertexContext unNamedVertexContext;
    /// ARENA: vertex of `ownedVertices`, or the unnamed one of this object; valid until `reset`;
    /// may be null.
    _MgfVertexContext *currentVertexRef;

  public:

    _MgfVertexRegistry();
    ~_MgfVertexRegistry();

    // The named context, or null when none has that name
    /// ARENA (return): vertex of the `ownedVertices` list, or null; valid until `reset`; never
    /// deleted by the caller.
    _MgfVertexContext *find(const String &name) const;

    // Creates and registers a new context for a name that find() does not know
    /// ARENA (return): new vertex of the `ownedVertices` list; deleted by the registry; never
    /// deleted by the caller.
    _MgfVertexContext *create(const String &name);

    // The context the vertex entities change
    /// ARENA (return): vertex of the registry, or null; valid until `reset`; never deleted by the
    /// caller.
    _MgfVertexContext *getCurrentVertex() const;
    /// ARENA: `vertexRef`: vertex of this registry, or null; never deleted here.
    void setCurrent(_MgfVertexContext *vertexRef);

    // The default vertex: the origin, with no normal
    const _MgfVertexContext &getDefaultVertexContext() const;

    // The unnamed context, cleared to the default vertex, becomes the current one
    /// ARENA (return): the unnamed vertex, an attribute of the registry; valid while it lives;
    /// never deleted by the caller.
    _MgfVertexContext *selectUnnamed();

    void reset();
};

#endif
