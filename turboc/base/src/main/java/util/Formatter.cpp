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
    /// BORROW: stream of the caller; must outlive this object, which closes it but never deletes
    /// it.
    OutputStream *streamRef;
    StringBuilder buffer;

    void
    writeBuffer()
    {
        const String text = buffer.toString();
        buffer.setLength(0);
        if ( !text.isEmpty() ) {
            streamRef->write(((const unsigned char *)(text.c_str())), 0, text.length());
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
    /// BORROW: `streamRef`: stream of the caller; must outlive this object, which closes it but
    /// never deletes it.
    explicit StreamAppendable(OutputStream *streamRef) : streamRef(streamRef), buffer() {}

    /// BORROW (return): this object; never deleted by the caller.
    Closeable *
    asCloseable()
    {
        return this;
    }

    /// BORROW (return): this object; never deleted by the caller.
    Flushable *
    asFlushable()
    {
        return this;
    }

    void
    flush()
    {
        writeBuffer();
        streamRef->flush();
    }

    void
    close()
    {
        try {
            flush();
        }
#ifndef VSDK_WITHOUT_EXCEPTIONS
        catch ( const IOException & ) {
            streamRef->close();
            throw;
        }
#endif
        streamRef->close();
    }
};

Formatter::Formatter():
    ownDestination(new StringBuilder()),
    destinationRef(NULL),
    lastException(NULL)
{
    destinationRef = ownDestination;
}

Formatter::Formatter(Appendable *destinationRef):
    ownDestination(NULL),
    destinationRef(destinationRef),
    lastException(NULL)
{
    if ( destinationRef == NULL ) {
        ownDestination = new StringBuilder();
        this->destinationRef = ownDestination;
    }
}

Formatter::Formatter(PrintStream *streamRef):
    ownDestination(NULL),
    destinationRef(streamRef),
    lastException(NULL)
{
}

Formatter::Formatter(OutputStream *streamRef):
    ownDestination(new StreamAppendable(streamRef)),
    destinationRef(NULL),
    lastException(NULL)
{
    destinationRef = ownDestination;
}

Formatter::~Formatter() {
    delete ownDestination;
    delete lastException;
}

void
Formatter::checkOpen() const {
    if ( destinationRef == NULL ) {
        throw FormatterClosedException();
    }
}

void
Formatter::recordException(const IOException &exception) {
    /// OWN: handed to `lastException`.
    IOException *copy = new IOException(exception);
    delete lastException;
    lastException = copy;
}

Formatter &
Formatter::format(const char *formatTextRef, ...) {
    checkOpen();
    if ( formatTextRef == NULL ) {
        return *this;
    }

    va_list arguments;
    va_start(arguments, formatTextRef);
    const String text = _CFormatter::toString(formatTextRef, arguments);
    va_end(arguments);

    try {
        destinationRef->append(text);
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
    return destinationRef;
}

String
Formatter::toString() const {
    checkOpen();
    /// BORROW: result of `Appendable::asStringBuilder`; valid in this function; never deleted here.
    const StringBuilder *builderRef = destinationRef->asStringBuilder();
    if ( builderRef == NULL ) {
        return String("");
    }
    return builderRef->toString();
}

void
Formatter::flush() {
    checkOpen();
    /// BORROW: result of `Appendable::asFlushable`; valid in this function; never deleted here.
    Flushable *flushableRef = destinationRef->asFlushable();
    if ( flushableRef == NULL ) {
        return;
    }
    try {
        flushableRef->flush();
    }
#ifndef VSDK_WITHOUT_EXCEPTIONS
    catch ( const IOException &exception ) {
        recordException(exception);
    }
#endif
}

void
Formatter::close() {
    if ( destinationRef == NULL ) {
        return;
    }
    /// BORROW: result of `Appendable::asCloseable`; valid in this function; never deleted here.
    Closeable *closeableRef = destinationRef->asCloseable();
    destinationRef = NULL;
    try {
        if ( closeableRef != NULL ) {
            closeableRef->close();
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
