#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/io/geometry/mgf/_MgfObjectContexts.h"

_MgfObjectContexts::_MgfObjectContexts(): objectNamesList() {
}

_MgfObjectContexts::~_MgfObjectContexts() {
    clear();
}

int
_MgfObjectContexts::pushName(const java::String &name) {
    if ( !objectNamesList.add(name) ) {
        return MgfError::MGF_ERROR_OUT_OF_MEMORY;
    }
    return MgfError::MGF_OK;
}

int
_MgfObjectContexts::popName() {
    const long int count = objectNamesList.size();
    if ( count < 1 ) {
        return MgfError::MGF_ERROR_UNMATCHED_CONTEXT_CLOSE;
    }
    objectNamesList.remove(count - 1);
    return MgfError::MGF_OK;
}

int
_MgfObjectContexts::getNumberOfOpenObjects() const {
    return static_cast<int>(objectNamesList.size());
}

const java::String &
_MgfObjectContexts::getInnermostName() const {
    return objectNamesList.get(objectNamesList.size() - 1);
}

void
_MgfObjectContexts::clear() {
    objectNamesList.clear();
}
