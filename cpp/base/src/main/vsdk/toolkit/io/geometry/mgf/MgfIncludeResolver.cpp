#include "vsdk/toolkit/io/geometry/mgf/MgfIncludeResolver.h"

MgfIncludeResolver::~MgfIncludeResolver() {
}

java::String
MgfIncludeResolver::resolve(const java::String &name, const java::String &includingName) {
    const int slashIndex = includingName.lastIndexOf('/');
    if ( slashIndex < 0 ) {
        return name;
    }
    return includingName.substring(0, slashIndex + 1) + name;
}
