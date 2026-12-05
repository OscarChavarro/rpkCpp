#include <stdarg.h>
#include <stdio.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/_CFormatter.h"
#include "vsdk/toolkit/common/Cpp98Support.h"

int
_CFormatter::vformat(char *buffer, int bufferSize, const char *format, va_list arguments)
{
    if ( buffer == NULL || bufferSize <= 0 || format == NULL ) {
        return -1;
    }
    const int written = vsnprintf(buffer, ((size_t)(bufferSize)), format, arguments);
    if ( written < 0 ) {
        buffer[0] = '\0';
    }
    return written;
}

String
_CFormatter::toString(const char *format, va_list arguments)
{
    if ( format == NULL ) {
        return String();
    }

    char localBuffer[256];
    va_list argumentsCopy;
    va_copy(argumentsCopy, arguments);
    const int required = vformat(localBuffer, ((int)(sizeof(localBuffer))), format, argumentsCopy);
    va_end(argumentsCopy);

    if ( required < 0 ) {
        return String();
    }
    if ( required < ((int)(sizeof(localBuffer))) ) {
        return String(localBuffer);
    }

    char *dynamicBuffer = new char[required + 1];
    va_copy(argumentsCopy, arguments);
    vformat(dynamicBuffer, required + 1, format, argumentsCopy);
    va_end(argumentsCopy);

    String result(dynamicBuffer);
    delete[] dynamicBuffer;
    return result;
}
