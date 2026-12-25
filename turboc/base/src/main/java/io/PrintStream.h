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
    /// BORROW: stream of the caller; must outlive this one; `close` closes it but never deletes it.
    OutputStream *streamRef;
    BOOLEAN autoFlush;
    BOOLEAN trouble;

    void
    recordTrouble() const;

    /// BORROW: `streamRef`, `textRef`: valid during the call; never deleted here.
    static void
    writeText(OutputStream *streamRef, const char *textRef);

    /// BORROW: `streamRef`, `formatRef`: valid during the call; never deleted here.
    static void
    writeFormatted(OutputStream *streamRef, const char *formatRef, va_list arguments);

  protected:
    void
    appendText(const String &text);

    void
    appendRange(const String &text, int start, int end);

    void
    appendCharacter(char ch);

  public:
    /// BORROW: `streamRef`: stream of the caller; must outlive this one; `close` closes it but
    /// never deletes it.
    explicit PrintStream(OutputStream *streamRef);

    /**
    @param autoFlush as Java: when true, the stream is flushed after each
    `println` and each `printf`
    */
    /// BORROW: `streamRef`: stream of the caller; must outlive this one; `close` closes it but
    /// never deletes it.
    PrintStream(OutputStream *streamRef, BOOLEAN autoFlush);

    void
    write(int value);

    /// BORROW: `bufferRef`: valid during the call; never deleted here.
    void
    write(const unsigned char *bufferRef, int offset, int length);

    /// BORROW: `formatRef`: valid during the call; never deleted here.
    PrintStream &
    printf(const char *formatRef, ...);

    PrintStream &
    append(const String &text);

    /**
    @throws IndexOutOfBoundsException when the range is not in the text
    */
    PrintStream &
    append(const String &text, int start, int end);

    PrintStream &
    append(char ch);

    /// BORROW (return): this object; never deleted by the caller.
    Closeable *
    asCloseable();

    /// BORROW (return): this object; never deleted by the caller.
    Flushable *
    asFlushable();

    /// BORROW: `textRef`: valid during the call; never deleted here.
    void
    print(const char *textRef) const;

    /// BORROW: `textRef`: valid during the call; never deleted here.
    void
    println(const char *textRef) const;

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
