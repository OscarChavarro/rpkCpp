#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/io/geometry/mgf/_MgfInputStack.h"

_MgfInputStack::_MgfInputStack(MgfIncludeResolver *inIncludeResolverRef):
    current(NULL),
    lastInputId(0),
    includeResolverRef(inIncludeResolverRef)
{
}

_MgfInputStack::~_MgfInputStack() {
    while ( current != NULL ) {
        pop();
    }
}

_MgfInput *
_MgfInputStack::getCurrent() const {
    return current;
}

MgfIncludeResolver *
_MgfInputStack::getIncludeResolver() const {
    return includeResolverRef;
}

void
_MgfInputStack::push(const String &fileName, PersistenceElement *source) {
    current = new _MgfInput(fileName, source, source, ++lastInputId, current);
}

void
_MgfInputStack::pushReference(const String &fileName, PersistenceElement *sourceRef) {
    current = new _MgfInput(fileName, NULL, sourceRef, ++lastInputId, current);
}

void
_MgfInputStack::pop() {
    if ( current == NULL ) {
        return;
    }
    /// OWN: input taken out of the stack; deleted in this function.
    _MgfInput *closed = current;
    current = closed->getPrevious();
    delete closed;
}
