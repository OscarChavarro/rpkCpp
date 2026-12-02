#include <cstdio>

#include "java/util/_CFormatter.h"

namespace java {

int
_CFormatter::vformat(char *buffer, int bufferSize, const char *format, va_list arguments)
{
    if ( buffer == nullptr || bufferSize <= 0 || format == nullptr ) {
        return -1;
    }
    const int written = std::vsnprintf(buffer, static_cast<std::size_t>(bufferSize), format, arguments);
    if ( written < 0 ) {
        buffer[0] = '\0';
    }
    return written;
}

String
_CFormatter::toString(const char *format, va_list arguments)
{
    if ( format == nullptr ) {
        return String();
    }

    char localBuffer[256];
    va_list argumentsCopy;
    va_copy(argumentsCopy, arguments);
    const int required = vformat(localBuffer, static_cast<int>(sizeof(localBuffer)), format, argumentsCopy);
    va_end(argumentsCopy);

    if ( required < 0 ) {
        return String();
    }
    if ( required < static_cast<int>(sizeof(localBuffer)) ) {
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

}
