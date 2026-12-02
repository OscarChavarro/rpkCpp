#ifndef __FORMATTER__
#define __FORMATTER__

#include "java/io/Closeable.h"
#include "java/io/Flushable.h"
#include "java/lang/Appendable.h"
#include "java/lang/String.h"
namespace java {

class IOException;
class OutputStream;
class PrintStream;

/**
C++ port of `java.util.Formatter`, with the formats of C `printf`. The
destination given to the constructor is not owned. As in Java, all the
operations but `close` and `ioException` throw `FormatterClosedException`
after `close`, and a failure of the destination is not thrown: `ioException`
gives it.
*/
class Formatter : public Closeable, public Flushable {
  private:
    /// Destination made by the formatter, or null
    Appendable *ownDestination;
    Appendable *destination;
    IOException *lastException;

    Formatter(const Formatter &);
    Formatter &operator=(const Formatter &);

    void
    checkOpen() const;

    void
    recordException(const IOException &exception);

  public:
    /**
    Formats to a new `StringBuilder`.
    */
    Formatter();

    /**
    @param destination null for a new `StringBuilder`
    */
    explicit Formatter(Appendable *destination);

    explicit Formatter(PrintStream *stream);

    /**
    The text is written to the stream by `flush` and `close`, or when there
    is much of it.
    */
    explicit Formatter(OutputStream *stream);

    /**
    As in Java, it does not close nor flush the destination.
    */
    ~Formatter() override;

    Formatter &
    format(const char *format, ...);

    /**
    @return the destination of the text. It is valid while the formatter is
    open or, when it was given to the constructor, while that one exists
    */
    Appendable *
    out() const;

    /**
    @return the text of the destination when it is a `StringBuilder`; an
    empty string for the others, whose text in Java is the name of their class
    */
    String
    toString() const;

    void
    flush() override;

    /**
    Closes also the destination, when it is `Closeable`.
    */
    void
    close() override;

    /**
    @return the last exception thrown by the destination, or null
    */
    const IOException *
    ioException() const;
};

}

#endif
