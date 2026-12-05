#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/io/context/VertexRegistryContext.h"

const Vector3Dd VertexRegistryContext::ZERO_VECTOR(0.0, 0.0, 0.0);

VertexRegistryContext::VertexRegistryContext():
    namedVertices(),
    ownedVertices(),
    defaultVertexContext(ZERO_VECTOR, ZERO_VECTOR, 0, 1, NULL),
    unNamedVertexContext(defaultVertexContext),
    currentVertex(&unNamedVertexContext)
{
}

VertexRegistryContext::~VertexRegistryContext() {
    deleteNamedVertices();
    currentVertex = NULL;
}

void
VertexRegistryContext::deleteNamedVertices() {
    for ( long i = 0; i < ownedVertices.size(); i++ ) {
        delete ownedVertices.get(i);
    }
    ownedVertices.clear();
    namedVertices.clear();
}

VertexContext *
VertexRegistryContext::find(const String &name) const {
    VertexContext * const *found = namedVertices.get(name);
    return found != NULL ? *found : NULL;
}

VertexContext *
VertexRegistryContext::create(const String &name) {
    VertexContext *vertex = new VertexContext();
    ownedVertices.add(vertex);
    namedVertices.put(name, vertex);
    return vertex;
}

void
VertexRegistryContext::reset() {
    unNamedVertexContext = defaultVertexContext;
    currentVertex = &unNamedVertexContext;
    deleteNamedVertices();
}
