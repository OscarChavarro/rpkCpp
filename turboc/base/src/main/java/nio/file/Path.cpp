#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/StringBuilder.h"
#include "java/nio/file/Path.h"

Path::Path(const String &normalizedPath):
    path(normalizedPath)
{
}

Path
Path::of(const String &first) {
    StringBuilder normalized;
    const int length = first.length();
    for ( int i = 0; i < length; i++ ) {
        const char c = first.charAt(i);
        const BOOLEAN repeated = i > 0 && first.charAt(i - 1) == '/';
        if ( c != '/' || !repeated ) {
            normalized.append(c);
        }
    }
    const int size = normalized.length();
    if ( size > 1 && normalized.charAt(size - 1) == '/' ) {
        normalized.setLength(size - 1);
    }
    return Path(normalized.toString());
}

String
Path::toString() const {
    return path;
}
