#include <stdarg.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "java/io/IOException.h"
#include "java/io/OutputStream.h"
#include "java/io/PrintStream.h"
#include "java/lang/StringBuilder.h"
#include "java/util/Formatter.h"
#include "java/util/FormatterClosedException.h"
#include "java/util/_CFormatter.h"

/**
Buffered text over a byte stream: the `BufferedWriter` used by the JDK.
*/
class StreamAppendable : public Appendable, public Closeable, public Flushable {
  private:
    OutputStream *stream;
    StringBuilder buffer;

    void
    writeBuffer()
    {
        const String text = buffer.toString();
        buffer.setLength(0);
        if ( !text.isEmpty() ) {
            stream->write(((const unsigned char *)(text.c_str())), 0, text.length());
        }
    }

    void
    writeFullBuffer()
    {
        if ( buffer.length() >= 8192 ) {
            writeBuffer();
        }
    }

  protected:
    void
    appendText(const String &text)
    {
        buffer.append(text);
        writeFullBuffer();
    }

    void
    appendRange(const String &text, int start, int end)
    {
        buffer.append(text, start, end);
        writeFullBuffer();
    }

    void
    appendCharacter(char ch)
    {
        buffer.append(ch);
        writeFullBuffer();
    }

  public:
    explicit StreamAppendable(OutputStream *stream) : stream(stream), buffer() {}

    Closeable *
    asCloseable()
    {
        return this;
    }

    Flushable *
    asFlushable()
    {
        return this;
    }

    void
    flush()
    {
        writeBuffer();
        stream->flush();
    }

    void
    close()
    {
        try {
            flush();
        }
#ifndef VSDK_WITHOUT_EXCEPTIONS
        catch ( const IOException & ) {
            stream->close();
            throw;
        }
#endif
        stream->close();
    }
};

Formatter::Formatter():
    ownDestination(new StringBuilder()),
    destination(NULL),
    lastException(NULL)
{
    destination = ownDestination;
}

Formatter::Formatter(Appendable *destination):
    ownDestination(NULL),
    destination(destination),
    lastException(NULL)
{
    if ( destination == NULL ) {
        ownDestination = new StringBuilder();
        this->destination = ownDestination;
    }
}

Formatter::Formatter(PrintStream *stream):
    ownDestination(NULL),
    destination(stream),
    lastException(NULL)
{
}

Formatter::Formatter(OutputStream *stream):
    ownDestination(new StreamAppendable(stream)),
    destination(NULL),
    lastException(NULL)
{
    destination = ownDestination;
}

Formatter::~Formatter() {
    delete ownDestination;
    delete lastException;
}

void
Formatter::checkOpen() const {
    if ( destination == NULL ) {
        throw FormatterClosedException();
    }
}

void
Formatter::recordException(const IOException &exception) {
    IOException *copy = new IOException(exception);
    delete lastException;
    lastException = copy;
}

Formatter &
Formatter::format(const char *formatText, ...) {
    checkOpen();
    if ( formatText == NULL ) {
        return *this;
    }

    va_list arguments;
    va_start(arguments, formatText);
    const String text = _CFormatter::toString(formatText, arguments);
    va_end(arguments);

    try {
        destination->append(text);
    }
#ifndef VSDK_WITHOUT_EXCEPTIONS
    catch ( const IOException &exception ) {
        recordException(exception);
    }
#endif
    return *this;
}

Appendable *
Formatter::out() const {
    checkOpen();
    return destination;
}

String
Formatter::toString() const {
    checkOpen();
    const StringBuilder *builder = destination->asStringBuilder();
    if ( builder == NULL ) {
        return String("");
    }
    return builder->toString();
}

void
Formatter::flush() {
    checkOpen();
    Flushable *flushable = destination->asFlushable();
    if ( flushable == NULL ) {
        return;
    }
    try {
        flushable->flush();
    }
#ifndef VSDK_WITHOUT_EXCEPTIONS
    catch ( const IOException &exception ) {
        recordException(exception);
    }
#endif
}

void
Formatter::close() {
    if ( destination == NULL ) {
        return;
    }
    Closeable *closeable = destination->asCloseable();
    destination = NULL;
    try {
        if ( closeable != NULL ) {
            closeable->close();
        }
    }
#ifndef VSDK_WITHOUT_EXCEPTIONS
    catch ( const IOException &exception ) {
        recordException(exception);
    }
#endif
    delete ownDestination;
    ownDestination = NULL;
}

const IOException *
Formatter::ioException() const {
    return lastException;
}
