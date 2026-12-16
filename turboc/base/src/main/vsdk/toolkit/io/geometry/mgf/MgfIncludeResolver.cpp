#include "vsdk/toolkit/io/geometry/mgf/MgfIncludeResolver.h"

MgfIncludeResolver::~MgfIncludeResolver() {
}

String
MgfIncludeResolver::resolve(const String &name, const String &includingName) {
    const int slashIndex = includingName.lastIndexOf('/');
    if ( slashIndex < 0 ) {
        return name;
    }
    return includingName.substring(0, slashIndex + 1) + name;
}
