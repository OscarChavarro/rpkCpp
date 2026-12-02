#include <cstdarg>

#include "java/io/IOException.h"
#include "java/io/OutputStream.h"
#include "java/io/PrintStream.h"
#include "java/lang/StringBuilder.h"
#include "java/util/Formatter.h"
#include "java/util/FormatterClosedException.h"
#include "java/util/_CFormatter.h"
namespace java {

namespace {

/**
Buffered text over a byte stream: the `BufferedWriter` used by the JDK.
*/
class StreamAppendable : public Appendable, public Closeable, public Flushable {
  private:
    OutputStream *stream;
    StringBuilder buffer;

    void
    writeBuffer() {
        const String text = buffer.toString();
        buffer.setLength(0);
        if ( !text.isEmpty() ) {
            stream->write(reinterpret_cast<const unsigned char *>(text.c_str()), 0, text.length());
        }
    }

    StreamAppendable &
    writeFullBuffer() {
        if ( buffer.length() >= 8192 ) {
            writeBuffer();
        }
        return *this;
    }

  public:
    explicit StreamAppendable(OutputStream *stream) : stream(stream), buffer() {}

    StreamAppendable &
    append(const String &text) override {
        buffer.append(text);
        return writeFullBuffer();
    }

    StreamAppendable &
    append(const String &text, int start, int end) override {
        buffer.append(text, start, end);
        return writeFullBuffer();
    }

    StreamAppendable &
    append(char ch) override {
        buffer.append(ch);
        return writeFullBuffer();
    }

    void
    flush() override {
        writeBuffer();
        stream->flush();
    }

    void
    close() override {
        try {
            flush();
        }
        catch ( const IOException & ) {
            stream->close();
            throw;
        }
        stream->close();
    }
};

}

Formatter::Formatter():
    ownDestination(new StringBuilder()),
    destination(ownDestination),
    lastException(nullptr)
{
}

Formatter::Formatter(Appendable *destination):
    ownDestination(destination == nullptr ? new StringBuilder() : nullptr),
    destination(destination == nullptr ? ownDestination : destination),
    lastException(nullptr)
{
}

Formatter::Formatter(PrintStream *stream):
    ownDestination(nullptr),
    destination(stream),
    lastException(nullptr)
{
}

Formatter::Formatter(OutputStream *stream):
    ownDestination(new StreamAppendable(stream)),
    destination(ownDestination),
    lastException(nullptr)
{
}

Formatter::~Formatter() {
    delete ownDestination;
    delete lastException;
}

void
Formatter::checkOpen() const {
    if ( destination == nullptr ) {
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
    if ( formatText == nullptr ) {
        return *this;
    }

    va_list arguments;
    va_start(arguments, formatText);
    const String text = _CFormatter::toString(formatText, arguments);
    va_end(arguments);

    try {
        destination->append(text);
    }
    catch ( const IOException &exception ) {
        recordException(exception);
    }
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
    const StringBuilder *builder = dynamic_cast<const StringBuilder *>(destination);
    return builder == nullptr ? String("") : builder->toString();
}

void
Formatter::flush() {
    checkOpen();
    Flushable *flushable = dynamic_cast<Flushable *>(destination);
    if ( flushable == nullptr ) {
        return;
    }
    try {
        flushable->flush();
    }
    catch ( const IOException &exception ) {
        recordException(exception);
    }
}

void
Formatter::close() {
    if ( destination == nullptr ) {
        return;
    }
    Closeable *closeable = dynamic_cast<Closeable *>(destination);
    destination = nullptr;
    try {
        if ( closeable != nullptr ) {
            closeable->close();
        }
    }
    catch ( const IOException &exception ) {
        recordException(exception);
    }
    delete ownDestination;
    ownDestination = nullptr;
}

const IOException *
Formatter::ioException() const {
    return lastException;
}

}
