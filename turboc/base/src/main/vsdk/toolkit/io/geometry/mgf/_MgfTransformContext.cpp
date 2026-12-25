#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/io/geometry/mgf/_MgfTransformContext.h"

_MgfTransformContext::_MgfTransformContext(const ArrayList<String> &inArguments, _MgfTransformArray *inArray, short inArgumentCount):
    arguments(inArguments),
    array(inArray),
    argumentCount(inArgumentCount),
    transform(),
    reversed(FALSE),
    id(0),
    previousRef(NULL)
{
}

_MgfTransformContext::~_MgfTransformContext() {
    delete array;
}

const ArrayList<String> &
_MgfTransformContext::getArguments() const {
    return arguments;
}

_MgfTransformArray *
_MgfTransformContext::getArray() const {
    return array;
}

short
_MgfTransformContext::getArgumentCount() const {
    return argumentCount;
}

const _MgfTransform &
_MgfTransformContext::getTransform() const {
    return transform;
}

BOOLEAN
_MgfTransformContext::isReversed() const {
    return reversed;
}

long
_MgfTransformContext::getId() const {
    return id;
}

void
_MgfTransformContext::setTransform(const _MgfTransform &inTransform, BOOLEAN inReversed, long inId) {
    transform = inTransform;
    reversed = inReversed;
    id = inId;
}

_MgfTransformContext *
_MgfTransformContext::getPrevious() const {
    return previousRef;
}

void
_MgfTransformContext::setPrevious(_MgfTransformContext *contextRef) {
    previousRef = contextRef;
}
