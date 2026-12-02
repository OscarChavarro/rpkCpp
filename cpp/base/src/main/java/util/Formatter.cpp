#include <cstdarg>
#include <cstdio>
#include <cstring>

#include "java/io/OutputStream.h"
#include "java/util/Formatter.h"
#include "java/util/_CFormatter.h"
namespace java {

java::String
Formatter::appendText(const java::String &left, const java::String &right) {
    const char *leftRaw = left.c_str();
    const char *rightRaw = right.c_str();
    const std::size_t leftLength = std::strlen(leftRaw);
    const std::size_t rightLength = std::strlen(rightRaw);

    char *joined = new char[leftLength + rightLength + 1];
    std::memcpy(joined, leftRaw, leftLength);
    std::memcpy(joined + leftLength, rightRaw, rightLength);
    joined[leftLength + rightLength] = '\0';

    java::String result(joined);
    delete[] joined;
    return result;
}

java::String
Formatter::formatToString(const char *formatText, va_list arguments) {
    return _CFormatter::toString(formatText, arguments);
}

Formatter::Formatter():
    outputStream(nullptr),
    content(),
    closed(false)
{
}

Formatter::Formatter(java::OutputStream *outputStream):
    outputStream(outputStream),
    content(),
    closed(false)
{
}

Formatter::~Formatter() {
    close();
}

java::OutputStream *
Formatter::out() const {
    return outputStream;
}

void
Formatter::flush() {
    if ( closed || outputStream == nullptr ) {
        return;
    }
    outputStream->flush();
}

void
Formatter::close() {
    if ( closed ) {
        return;
    }
    flush();
    outputStream = nullptr;
    closed = true;
}

Formatter &
Formatter::format(const char *formatText, ...) {
    if ( closed || formatText == nullptr ) {
        return *this;
    }

    va_list arguments;
    va_start(arguments, formatText);
    const java::String text = formatToString(formatText, arguments);
    va_end(arguments);

    content = appendText(content, text);
    if ( outputStream != nullptr && !text.isEmpty() ) {
        outputStream->write(reinterpret_cast<const unsigned char *>(text.c_str()), 0, text.length());
    }
    return *this;
}

int
Formatter::format(char *buffer, int bufferSize, const char *formatText, ...) {
    va_list arguments;
    va_start(arguments, formatText);
    const int written = _CFormatter::vformat(buffer, bufferSize, formatText, arguments);
    va_end(arguments);
    return written;
}

}
