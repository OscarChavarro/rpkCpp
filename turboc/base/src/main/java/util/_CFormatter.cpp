#include <stdarg.h>
#include <stdio.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/_CFormatter.h"
#include "vsdk/toolkit/common/Cpp98Support.h"

int
_CFormatter::vformat(char *bufferRef, int bufferSize, const char *formatRef, va_list arguments)
{
    if ( bufferRef == NULL || bufferSize <= 0 || formatRef == NULL ) {
        return -1;
    }
    const int written = vsnprintf(bufferRef, ((size_t)(bufferSize)), formatRef, arguments);
    if ( written < 0 ) {
        bufferRef[0] = '\0';
    }
    return written;
}

String
_CFormatter::toString(const char *formatRef, va_list arguments)
{
    if ( formatRef == NULL ) {
        return String();
    }

    char localBuffer[256];
    va_list argumentsCopy;
    va_copy(argumentsCopy, arguments);
    const int required = vformat(localBuffer, ((int)(sizeof(localBuffer))), formatRef, argumentsCopy);
    va_end(argumentsCopy);

    if ( required < 0 ) {
        return String();
    }
    if ( required < ((int)(sizeof(localBuffer))) ) {
        return String(localBuffer);
    }

    /// OWN: deleted in this function.
    char *dynamicBuffer = new char[required + 1];
    va_copy(argumentsCopy, arguments);
    vformat(dynamicBuffer, required + 1, formatRef, argumentsCopy);
    va_end(argumentsCopy);

    String result(dynamicBuffer);
    delete[] dynamicBuffer;
    return result;
}
