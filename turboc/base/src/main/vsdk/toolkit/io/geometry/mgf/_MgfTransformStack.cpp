#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/io/geometry/mgf/_MgfTransformStack.h"

_MgfTransformStack::_MgfTransformStack():
    current(NULL)
{
}

_MgfTransformStack::~_MgfTransformStack() {
    while ( current != NULL ) {
        pop();
    }
}

_MgfTransformContext *
_MgfTransformStack::getCurrent() const {
    return current;
}

void
_MgfTransformStack::push(_MgfTransformContext *transform) {
    transform->setPrevious(current);
    current = transform;
}

void
_MgfTransformStack::pop() {
    /// OWN: context taken out of the stack; deleted in this function.
    _MgfTransformContext *popped = current;
    current = popped->getPrevious();
    delete popped;
}

int
_MgfTransformStack::argumentCountFor(const _MgfTransformContext *transformRef) {
    return transformRef == NULL ? 0 : transformRef->getArgumentCount();
}
