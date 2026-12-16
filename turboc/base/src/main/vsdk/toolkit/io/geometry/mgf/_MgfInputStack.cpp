#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/io/geometry/mgf/_MgfInputStack.h"

_MgfInputStack::_MgfInputStack(MgfIncludeResolver *inIncludeResolver):
    current(NULL),
    lastInputId(0),
    includeResolver(inIncludeResolver)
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
    return includeResolver;
}

void
_MgfInputStack::push(const String &fileName, PersistenceElement *source, BOOLEAN ownsSource) {
    current = new _MgfInput(fileName, source, ownsSource, ++lastInputId, current);
}

void
_MgfInputStack::pop() {
    if ( current == NULL ) {
        return;
    }
    _MgfInput *closed = current;
    current = closed->getPrevious();
    delete closed;
}
