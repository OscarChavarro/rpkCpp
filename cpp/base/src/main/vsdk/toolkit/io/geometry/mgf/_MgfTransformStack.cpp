#include "vsdk/toolkit/io/geometry/mgf/_MgfTransformStack.h"

_MgfTransformStack::_MgfTransformStack():
    current(nullptr)
{
}

_MgfTransformStack::~_MgfTransformStack() {
    while ( current != nullptr ) {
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
    _MgfTransformContext *popped = current;
    current = popped->getPrevious();
    delete popped;
}

int
_MgfTransformStack::argumentCountFor(const _MgfTransformContext *transform) {
    return transform == nullptr ? 0 : transform->getArgumentCount();
}
