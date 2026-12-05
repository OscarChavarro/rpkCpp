#include <string.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "java/io/IOException.h"
#include "java/io/PrintStream.h"
#include "java/lang/IndexOutOfBoundsException.h"
#include "java/util/_CFormatter.h"

PrintStream::PrintStream(OutputStream *stream):
    stream(stream), autoFlush(FALSE), trouble(FALSE)
{
}

PrintStream::PrintStream(OutputStream *stream, BOOLEAN autoFlush):
    stream(stream), autoFlush(autoFlush), trouble(FALSE)
{
}

// The methods that print are const (no `mutable` in Turbo C++ 3.0)
void
PrintStream::recordTrouble() const {
    ((PrintStream *)this)->trouble = TRUE;
}

void
PrintStream::writeText(OutputStream *stream, const char *text) {
    if ( stream == NULL || text == NULL ) {
        return;
    }
    const int length = ((int)(strlen(text)));
    if ( length <= 0 ) {
        return;
    }
    stream->write(((const unsigned char *)(text)), 0, length);
}

void
PrintStream::writeFormatted(OutputStream *stream, const char *format, va_list arguments) {
    if ( stream == NULL || format == NULL ) {
        return;
    }
    const String text = _CFormatter::toString(format, arguments);
    if ( !text.isEmpty() ) {
        writeText(stream, text.c_str());
    }
}

void
PrintStream::write(int value) {
    if ( stream == NULL ) {
        return;
    }
    try {
        stream->write(value);
        if ( autoFlush && value == '\n' ) {
            stream->flush();
        }
    }
#ifndef VSDK_WITHOUT_EXCEPTIONS
    catch ( const IOException & ) {
        trouble = TRUE;
    }
#endif
}

void
PrintStream::write(const unsigned char *buffer, int offset, int length) {
    if ( stream == NULL ) {
        return;
    }
    try {
        stream->write(buffer, offset, length);
        if ( autoFlush ) {
            stream->flush();
        }
    }
#ifndef VSDK_WITHOUT_EXCEPTIONS
    catch ( const IOException & ) {
        trouble = TRUE;
    }
#endif
}

PrintStream &
PrintStream::printf(const char *format, ...) {
    if ( stream == NULL || format == NULL ) {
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
#ifndef VSDK_WITHOUT_EXCEPTIONS
    catch ( const IOException & ) {
        trouble = TRUE;
    }
#endif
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
    char text[2];
    text[0] = ch;
    text[1] = '\0';
    print(text);
    return *this;
}

void
PrintStream::appendText(const String &text) {
    append(text);
}

void
PrintStream::appendRange(const String &text, int start, int end) {
    append(text, start, end);
}

void
PrintStream::appendCharacter(char ch) {
    append(ch);
}

Closeable *
PrintStream::asCloseable() {
    return this;
}

Flushable *
PrintStream::asFlushable() {
    return this;
}

void
PrintStream::print(const char *text) const {
    try {
        writeText(stream, text);
    }
#ifndef VSDK_WITHOUT_EXCEPTIONS
    catch ( const IOException & ) {
        recordTrouble();
    }
#endif
}

void
PrintStream::println(const char *text) const {
    if ( stream == NULL ) {
        return;
    }
    try {
        writeText(stream, text);
        stream->write('\n');
        if ( autoFlush ) {
            stream->flush();
        }
    }
#ifndef VSDK_WITHOUT_EXCEPTIONS
    catch ( const IOException & ) {
        recordTrouble();
    }
#endif
}

void
PrintStream::println() const {
    if ( stream == NULL ) {
        return;
    }
    try {
        stream->write('\n');
        if ( autoFlush ) {
            stream->flush();
        }
    }
#ifndef VSDK_WITHOUT_EXCEPTIONS
    catch ( const IOException & ) {
        recordTrouble();
    }
#endif
}

void
PrintStream::flush() {
    if ( stream == NULL ) {
        return;
    }
    try {
        stream->flush();
    }
#ifndef VSDK_WITHOUT_EXCEPTIONS
    catch ( const IOException & ) {
        trouble = TRUE;
    }
#endif
}

void
PrintStream::close() {
    if ( stream == NULL ) {
        return;
    }
    try {
        stream->close();
    }
#ifndef VSDK_WITHOUT_EXCEPTIONS
    catch ( const IOException & ) {
        trouble = TRUE;
    }
#endif
    stream = NULL;
}

BOOLEAN
PrintStream::checkError() {
    flush();
    return trouble;
}
