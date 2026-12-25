#ifndef __INPUT_STREAM__
#define __INPUT_STREAM__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/Class.h"

class InputStream {
  public:
    /**
    C++ port note: legacy compilers have no dynamic_cast (see `Class`). The
    subclasses that are not described have the class of their superclass.
    */
    static const Class CLASS;
    /// BORROW (return): address of `CLASS`; never deleted by the caller.
    virtual const Class *getClass() const;
    BOOLEAN instanceOf(const Class &type) const;

    virtual int read() = 0;
    /// BORROW: `bufferRef`: valid during the call; never deleted here.
    virtual int read(unsigned char *bufferRef, int offset, int length) = 0;
    virtual void close() = 0;
    virtual void dispose();
    virtual ~InputStream();

    /**
    As Java `InputStream.skip`: skips up to `count` bytes and returns the
    number of bytes skipped (0 at the end of the stream or when `count` is
    not positive). This default implementation reads and discards.
    */
    virtual long skip(long count);

    /**
    As Java `InputStream.available`: an estimate of the bytes that can be read
    without blocking. 0 by default.
    */
    virtual int available();
};

#endif
