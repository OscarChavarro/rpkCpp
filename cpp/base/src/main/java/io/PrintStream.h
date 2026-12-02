#ifndef __PRINT_STREAM__
#define __PRINT_STREAM__

#include <cstdarg>

#include "java/io/OutputStream.h"
#include "java/lang/Appendable.h"
namespace java {

/**
C++ port of `java.io.PrintStream`. As in Java, it never throws
`IOException`: a failed write, flush or close of the wrapped stream is
recorded, and `checkError` reports it.
*/
class PrintStream : public OutputStream, public Appendable {
  private:
    OutputStream *stream;
    bool autoFlush;
    mutable bool trouble;

    static void
    writeText(OutputStream *stream, const char *text);

    static void
    writeFormatted(OutputStream *stream, const char *format, va_list arguments);

  public:
    explicit PrintStream(OutputStream *stream);

    /**
    @param autoFlush as Java: when true, the stream is flushed after each
    `println` and each `printf`
    */
    PrintStream(OutputStream *stream, bool autoFlush);

    void
    write(int value) override;

    void
    write(const unsigned char *buffer, int offset, int length) override;

    PrintStream &
    printf(const char *format, ...);

    PrintStream &
    append(const String &text) override;

    PrintStream &
    append(const String &text, int start, int end) override;

    PrintStream &
    append(char ch) override;

    void
    print(const char *text) const;

    void
    println(const char *text) const;

    void
    println() const;

    void
    flush() override;

    /**
    Closes the wrapped stream.
    */
    void
    close() override;

    /**
    As Java: flushes the stream when it is open and tells whether any
    operation on it failed.
    */
    bool
    checkError();
};

}

#endif
