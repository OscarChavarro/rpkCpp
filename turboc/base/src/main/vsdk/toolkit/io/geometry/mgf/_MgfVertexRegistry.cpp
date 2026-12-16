#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/io/geometry/mgf/_MgfVertexRegistry.h"

_MgfVertexRegistry::_MgfVertexRegistry():
    namedVertices(),
    ownedVertices(),
    defaultVertexContext(_MgfVertexContext::defaultVertex()),
    unNamedVertexContext(defaultVertexContext),
    currentVertex(&unNamedVertexContext)
{
}

_MgfVertexRegistry::~_MgfVertexRegistry() {
    deleteNamedVertices();
    currentVertex = NULL;
}

void
_MgfVertexRegistry::deleteNamedVertices() {
    for ( long i = 0; i < ownedVertices.size(); i++ ) {
        delete ownedVertices.get(i);
    }
    ownedVertices.clear();
    namedVertices.clear();
}

_MgfVertexContext *
_MgfVertexRegistry::find(const String &name) const {
    _MgfVertexContext * const *found = namedVertices.get(name);
    return found != NULL ? *found : (_MgfVertexContext *)NULL;
}

_MgfVertexContext *
_MgfVertexRegistry::create(const String &name) {
    _MgfVertexContext *vertex = new _MgfVertexContext();
    ownedVertices.add(vertex);
    namedVertices.put(name, vertex);
    return vertex;
}

_MgfVertexContext *
_MgfVertexRegistry::getCurrentVertex() const {
    return currentVertex;
}

void
_MgfVertexRegistry::setCurrent(_MgfVertexContext *vertex) {
    currentVertex = vertex;
}

const _MgfVertexContext &
_MgfVertexRegistry::getDefaultVertexContext() const {
    return defaultVertexContext;
}

_MgfVertexContext *
_MgfVertexRegistry::selectUnnamed() {
    unNamedVertexContext = defaultVertexContext;
    currentVertex = &unNamedVertexContext;
    return currentVertex;
}

void
_MgfVertexRegistry::reset() {
    unNamedVertexContext = defaultVertexContext;
    currentVertex = &unNamedVertexContext;
    deleteNamedVertices();
}
