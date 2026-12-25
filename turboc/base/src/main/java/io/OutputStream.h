#ifndef __OUTPUT_STREAM__
#define __OUTPUT_STREAM__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/io/Closeable.h"
#include "java/io/Flushable.h"
#include "java/lang/Class.h"

class OutputStream : public Closeable, public Flushable {
  public:
    /**
    C++ port note: legacy compilers have no dynamic_cast (see `Class`). The
    subclasses that are not described have the class of their superclass.
    */
    static const Class CLASS;
    /// BORROW (return): address of `CLASS`; never deleted by the caller.
    virtual const Class *getClass() const;
    BOOLEAN instanceOf(const Class &type) const;

    virtual void write(int value) = 0;
    /// BORROW: `bufferRef`: valid during the call; never deleted here.
    virtual void write(const unsigned char *bufferRef, int offset, int length) = 0;
    virtual void flush() = 0;
    virtual void close() = 0;
    virtual void dispose() {}
    virtual ~OutputStream() {}
};

#endif
