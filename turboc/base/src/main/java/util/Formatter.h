#ifndef __FORMATTER__
#define __FORMATTER__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/io/Closeable.h"
#include "java/io/Flushable.h"
#include "java/lang/Appendable.h"
#include "java/lang/String.h"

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
    /// OWN: deleted in `Formatter::close`, `Formatter::~Formatter`.
    Appendable *ownDestination;
    /// BORROW: the destination made by this formatter, or the one of the caller, which must outlive
    /// it; null once closed.
    Appendable *destinationRef;
    /// OWN: deleted in `Formatter::recordException`, `Formatter::~Formatter`.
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
    @param destinationRef null for a new `StringBuilder`
    */
    /// BORROW: `destinationRef`: destination of the caller, or null to make one; must outlive this
    /// formatter; never deleted here.
    explicit Formatter(Appendable *destinationRef);

    /// BORROW: `streamRef`: stream of the caller; must outlive this formatter, whose `close` closes
    /// it but never deletes it.
    explicit Formatter(PrintStream *streamRef);

    /**
    The text is written to the stream by `flush` and `close`, or when there
    is much of it.
    */
    /// BORROW: `streamRef`: stream of the caller; must outlive this formatter, whose `close` closes
    /// it but never deletes it.
    explicit Formatter(OutputStream *streamRef);

    /**
    As in Java, it does not close nor flush the destination.
    */
    virtual ~Formatter();

    /// BORROW: `formatRef`: valid during the call; never deleted here.
    Formatter &
    format(const char *formatRef, ...);

    /**
    @return the destination of the text. It is valid while the formatter is
    open or, when it was given to the constructor, while that one exists
    */
    /// BORROW (return): destination of this formatter or of the caller; valid while the formatter
    /// is open; never deleted here.
    Appendable *
    out() const;

    /**
    @return the text of the destination when it is a `StringBuilder`; an
    empty string for the others, whose text in Java is the name of their class
    */
    String
    toString() const;

    void
    flush();

    /**
    Closes also the destination, when it is `Closeable`.
    */
    void
    close();

    /**
    @return the last exception thrown by the destination, or null
    */
    /// BORROW (return): exception kept by this formatter, or null; valid until the next one or its
    /// end; never deleted.
    const IOException *
    ioException() const;
};


#endif
