#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/io/geometry/mgf/_MgfVertexRegistry.h"

_MgfVertexRegistry::_MgfVertexRegistry():
    namedVertices(),
    ownedVertices(),
    defaultVertexContext(_MgfVertexContext::defaultVertex()),
    unNamedVertexContext(defaultVertexContext),
    currentVertexRef(&unNamedVertexContext)
{
}

_MgfVertexRegistry::~_MgfVertexRegistry() {
    deleteNamedVertices();
    currentVertexRef = NULL;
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
    /// BORROW: result of `HashMap::get`; valid in this function; never deleted here.
    _MgfVertexContext * const *foundRef = namedVertices.get(name);
    return foundRef != NULL ? *foundRef : (_MgfVertexContext *)NULL;
}

_MgfVertexContext *
_MgfVertexRegistry::create(const String &name) {
    /// OWN: handed to list `ownedVertices`, handed to list `namedVertices`, returned to the caller.
    _MgfVertexContext *vertex = new _MgfVertexContext();
    ownedVertices.add(vertex);
    namedVertices.put(name, vertex);
    return vertex;
}

_MgfVertexContext *
_MgfVertexRegistry::getCurrentVertex() const {
    return currentVertexRef;
}

void
_MgfVertexRegistry::setCurrent(_MgfVertexContext *vertexRef) {
    currentVertexRef = vertexRef;
}

const _MgfVertexContext &
_MgfVertexRegistry::getDefaultVertexContext() const {
    return defaultVertexContext;
}

_MgfVertexContext *
_MgfVertexRegistry::selectUnnamed() {
    unNamedVertexContext = defaultVertexContext;
    currentVertexRef = &unNamedVertexContext;
    return currentVertexRef;
}

void
_MgfVertexRegistry::reset() {
    unNamedVertexContext = defaultVertexContext;
    currentVertexRef = &unNamedVertexContext;
    deleteNamedVertices();
}
