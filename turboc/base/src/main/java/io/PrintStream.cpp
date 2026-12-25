#include <string.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "java/io/IOException.h"
#include "java/io/PrintStream.h"
#include "java/lang/IndexOutOfBoundsException.h"
#include "java/util/_CFormatter.h"

PrintStream::PrintStream(OutputStream *streamRef):
    streamRef(streamRef), autoFlush(FALSE), trouble(FALSE)
{
}

PrintStream::PrintStream(OutputStream *streamRef, BOOLEAN autoFlush):
    streamRef(streamRef), autoFlush(autoFlush), trouble(FALSE)
{
}

// The methods that print are const (no `mutable` in Turbo C++ 3.0)
void
PrintStream::recordTrouble() const {
    ((PrintStream *)this)->trouble = TRUE;
}

void
PrintStream::writeText(OutputStream *streamRef, const char *textRef) {
    if ( streamRef == NULL || textRef == NULL ) {
        return;
    }
    const int length = ((int)(strlen(textRef)));
    if ( length <= 0 ) {
        return;
    }
    streamRef->write(((const unsigned char *)(textRef)), 0, length);
}

void
PrintStream::writeFormatted(OutputStream *streamRef, const char *formatRef, va_list arguments) {
    if ( streamRef == NULL || formatRef == NULL ) {
        return;
    }
    const String text = _CFormatter::toString(formatRef, arguments);
    if ( !text.isEmpty() ) {
        writeText(streamRef, text.c_str());
    }
}

void
PrintStream::write(int value) {
    if ( streamRef == NULL ) {
        return;
    }
    try {
        streamRef->write(value);
        if ( autoFlush && value == '\n' ) {
            streamRef->flush();
        }
    }
#ifndef VSDK_WITHOUT_EXCEPTIONS
    catch ( const IOException & ) {
        trouble = TRUE;
    }
#endif
}

void
PrintStream::write(const unsigned char *bufferRef, int offset, int length) {
    if ( streamRef == NULL ) {
        return;
    }
    try {
        streamRef->write(bufferRef, offset, length);
        if ( autoFlush ) {
            streamRef->flush();
        }
    }
#ifndef VSDK_WITHOUT_EXCEPTIONS
    catch ( const IOException & ) {
        trouble = TRUE;
    }
#endif
}

PrintStream &
PrintStream::printf(const char *formatRef, ...) {
    if ( streamRef == NULL || formatRef == NULL ) {
        return *this;
    }
    va_list arguments;
    va_start(arguments, formatRef);
    try {
        writeFormatted(streamRef, formatRef, arguments);
        if ( autoFlush ) {
            streamRef->flush();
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
PrintStream::print(const char *textRef) const {
    try {
        writeText(streamRef, textRef);
    }
#ifndef VSDK_WITHOUT_EXCEPTIONS
    catch ( const IOException & ) {
        recordTrouble();
    }
#endif
}

void
PrintStream::println(const char *textRef) const {
    if ( streamRef == NULL ) {
        return;
    }
    try {
        writeText(streamRef, textRef);
        streamRef->write('\n');
        if ( autoFlush ) {
            streamRef->flush();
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
    if ( streamRef == NULL ) {
        return;
    }
    try {
        streamRef->write('\n');
        if ( autoFlush ) {
            streamRef->flush();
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
    if ( streamRef == NULL ) {
        return;
    }
    try {
        streamRef->flush();
    }
#ifndef VSDK_WITHOUT_EXCEPTIONS
    catch ( const IOException & ) {
        trouble = TRUE;
    }
#endif
}

void
PrintStream::close() {
    if ( streamRef == NULL ) {
        return;
    }
    try {
        streamRef->close();
    }
#ifndef VSDK_WITHOUT_EXCEPTIONS
    catch ( const IOException & ) {
        trouble = TRUE;
    }
#endif
    streamRef = NULL;
}

BOOLEAN
PrintStream::checkError() {
    flush();
    return trouble;
}
