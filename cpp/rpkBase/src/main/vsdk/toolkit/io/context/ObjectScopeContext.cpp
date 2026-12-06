#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/io/context/ObjectScopeContext.h"

ObjectScopeContext::ObjectScopeContext(): objectNamesList() {
}

ObjectScopeContext::~ObjectScopeContext() {
    clear();
}

int
ObjectScopeContext::pushName(const java::String &name) {
    if ( !objectNamesList.add(name) ) {
        return ParseErrorContext::MGF_ERROR_OUT_OF_MEMORY;
    }
    return ParseErrorContext::MGF_OK;
}

int
ObjectScopeContext::popName() {
    const long int count = objectNamesList.size();
    if ( count < 1 ) {
        return ParseErrorContext::MGF_ERROR_UNMATCHED_CONTEXT_CLOSE;
    }
    objectNamesList.remove(count - 1);
    return ParseErrorContext::MGF_OK;
}

int
ObjectScopeContext::getNumberOfOpenObjects() const {
    return static_cast<int>(objectNamesList.size());
}

const java::String &
ObjectScopeContext::getInnermostName() const {
    return objectNamesList.get(objectNamesList.size() - 1);
}

void
ObjectScopeContext::clear() {
    objectNamesList.clear();
}
