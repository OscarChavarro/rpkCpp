#include "vsdk/toolkit/io/geometry/mgf/_MgfInputStack.h"

_MgfInputStack::_MgfInputStack(MgfIncludeResolver *inIncludeResolver):
    current(nullptr),
    lastInputId(0),
    includeResolver(inIncludeResolver)
{
}

_MgfInputStack::~_MgfInputStack() {
    while ( current != nullptr ) {
        pop();
    }
}

_MgfInput *
_MgfInputStack::getCurrent() const {
    return current;
}

MgfIncludeResolver *
_MgfInputStack::getIncludeResolver() const {
    return includeResolver;
}

void
_MgfInputStack::push(const java::String &fileName, PersistenceElement *source, bool ownsSource) {
    current = new _MgfInput(fileName, source, ownsSource, ++lastInputId, current);
}

void
_MgfInputStack::pop() {
    if ( current == nullptr ) {
        return;
    }
    _MgfInput *closed = current;
    current = closed->getPrevious();
    delete closed;
}
