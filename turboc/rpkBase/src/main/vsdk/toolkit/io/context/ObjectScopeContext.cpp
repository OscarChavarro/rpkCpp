#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/io/context/ObjectScopeContext.h"

ObjectScopeContext::ObjectScopeContext(): objectNamesList() {
}

ObjectScopeContext::~ObjectScopeContext() {
    clear();
}

int
ObjectScopeContext::pushName(const String &name) {
    if ( !objectNamesList.add(name) ) {
        return MGF_ERROR_OUT_OF_MEMORY;
    }
    return MGF_OK;
}

int
ObjectScopeContext::popName() {
    const long int count = objectNamesList.size();
    if ( count < 1 ) {
        return MGF_ERRR_UNMTC_CNTXT_CLS;
    }
    objectNamesList.remove(count - 1);
    return MGF_OK;
}

int
ObjectScopeContext::getNumberOfOpenObjects() const {
    return (int)objectNamesList.size();
}

const String &
ObjectScopeContext::getInnermostName() const {
    return objectNamesList.get(objectNamesList.size() - 1);
}

void
ObjectScopeContext::clear() {
    objectNamesList.clear();
}
