#ifndef __PRINT_STREAM__
#define __PRINT_STREAM__

#include <stdarg.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "java/io/OutputStream.h"
#include "java/lang/Appendable.h"

/**
C++ port of `java.io.PrintStream`. As in Java, it never throws
`IOException`: a failed write, flush or close of the wrapped stream is
recorded, and `checkError` reports it.
*/
class PrintStream : public OutputStream, public Appendable {
  private:
    OutputStream *stream;
    BOOLEAN autoFlush;
    BOOLEAN trouble;

    void
    recordTrouble() const;

    static void
    writeText(OutputStream *stream, const char *text);

    static void
    writeFormatted(OutputStream *stream, const char *format, va_list arguments);

  protected:
    void
    appendText(const String &text);

    void
    appendRange(const String &text, int start, int end);

    void
    appendCharacter(char ch);

  public:
    explicit PrintStream(OutputStream *stream);

    /**
    @param autoFlush as Java: when true, the stream is flushed after each
    `println` and each `printf`
    */
    PrintStream(OutputStream *stream, BOOLEAN autoFlush);

    void
    write(int value);

    void
    write(const unsigned char *buffer, int offset, int length);

    PrintStream &
    printf(const char *format, ...);

    PrintStream &
    append(const String &text);

    /**
    @throws IndexOutOfBoundsException when the range is not in the text
    */
    PrintStream &
    append(const String &text, int start, int end);

    PrintStream &
    append(char ch);

    Closeable *
    asCloseable();

    Flushable *
    asFlushable();

    void
    print(const char *text) const;

    void
    println(const char *text) const;

    void
    println() const;

    void
    flush();

    /**
    Closes the wrapped stream.
    */
    void
    close();

    /**
    As Java: flushes the stream when it is open and tells whether any
    operation on it failed.
    */
    BOOLEAN
    checkError();
};

#endif
