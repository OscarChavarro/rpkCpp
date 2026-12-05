#include <stdarg.h>
#include <stdio.h>

#include "vsdk/toolkit/common/logging/LoggerFormat.h"

String
LoggerFormat::format(const char *text, ...) {
    char localBuffer[512];
    va_list arguments;

    va_start(arguments, text);
    const int required = vsnprintf(localBuffer, sizeof(localBuffer), text, arguments);
    va_end(arguments);
    if ( required < 0 ) {
        return String();
    }
    if ( required < ((int)(sizeof(localBuffer))) ) {
        return String(localBuffer);
    }

    char *dynamicBuffer = new char[required + 1];
    va_start(arguments, text);
    vsnprintf(dynamicBuffer, ((size_t)(required + 1)), text, arguments);
    va_end(arguments);
    const String message(dynamicBuffer);
    delete[] dynamicBuffer;
    return message;
}
