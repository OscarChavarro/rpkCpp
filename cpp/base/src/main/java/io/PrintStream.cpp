#include <cstdio>
#include <cstring>

#include "java/io/IOException.h"
#include "java/io/PrintStream.h"
#include "java/lang/IndexOutOfBoundsException.h"
#include "java/util/_CFormatter.h"
namespace java {

PrintStream::PrintStream(OutputStream *stream):
    stream(stream), autoFlush(false), trouble(false)
{
}

PrintStream::PrintStream(OutputStream *stream, bool autoFlush):
    stream(stream), autoFlush(autoFlush), trouble(false)
{
}

void
PrintStream::writeText(OutputStream *stream, const char *text) {
    if ( stream == nullptr || text == nullptr ) {
        return;
    }
    const int length = static_cast<int>(std::strlen(text));
    if ( length <= 0 ) {
        return;
    }
    stream->write(reinterpret_cast<const unsigned char *>(text), 0, length);
}

void
PrintStream::writeFormatted(OutputStream *stream, const char *format, va_list arguments) {
    if ( stream == nullptr || format == nullptr ) {
        return;
    }
    const String text = _CFormatter::toString(format, arguments);
    if ( !text.isEmpty() ) {
        writeText(stream, text.c_str());
    }
}

void
PrintStream::write(int value) {
    if ( stream == nullptr ) {
        return;
    }
    try {
        stream->write(value);
        if ( autoFlush && value == '\n' ) {
            stream->flush();
        }
    }
    catch ( const IOException & ) {
        trouble = true;
    }
}

void
PrintStream::write(const unsigned char *buffer, int offset, int length) {
    if ( stream == nullptr ) {
        return;
    }
    try {
        stream->write(buffer, offset, length);
        if ( autoFlush ) {
            stream->flush();
        }
    }
    catch ( const IOException & ) {
        trouble = true;
    }
}

PrintStream &
PrintStream::printf(const char *format, ...) {
    if ( stream == nullptr || format == nullptr ) {
        return *this;
    }
    va_list arguments;
    va_start(arguments, format);
    try {
        writeFormatted(stream, format, arguments);
        if ( autoFlush ) {
            stream->flush();
        }
    }
    catch ( const IOException & ) {
        trouble = true;
    }
    va_end(arguments);
    return *this;
}

PrintStream &
PrintStream::append(const String &text) {
    print(text.c_str());
    return *this;
}

PrintStream &
PrintStream::append(const String &text, int start, int end) {
    if ( start < 0 || start > end || end > text.length() ) {
        throw IndexOutOfBoundsException("PrintStream::append: range not in the text");
    }
    return append(text.substring(start, end));
}

PrintStream &
PrintStream::append(char ch) {
    const char text[] = {ch, '\0'};
    print(text);
    return *this;
}

void
PrintStream::print(const char *text) const {
    try {
        writeText(stream, text);
    }
    catch ( const IOException & ) {
        trouble = true;
    }
}

void
PrintStream::println(const char *text) const {
    if ( stream == nullptr ) {
        return;
    }
    try {
        writeText(stream, text);
        stream->write('\n');
        if ( autoFlush ) {
            stream->flush();
        }
    }
    catch ( const IOException & ) {
        trouble = true;
    }
}

void
PrintStream::println() const {
    if ( stream == nullptr ) {
        return;
    }
    try {
        stream->write('\n');
        if ( autoFlush ) {
            stream->flush();
        }
    }
    catch ( const IOException & ) {
        trouble = true;
    }
}

void
PrintStream::flush() {
    if ( stream == nullptr ) {
        return;
    }
    try {
        stream->flush();
    }
    catch ( const IOException & ) {
        trouble = true;
    }
}

void
PrintStream::close() {
    if ( stream == nullptr ) {
        return;
    }
    try {
        stream->close();
    }
    catch ( const IOException & ) {
        trouble = true;
    }
    stream = nullptr;
}

bool
PrintStream::checkError() {
    flush();
    return trouble;
}

}
