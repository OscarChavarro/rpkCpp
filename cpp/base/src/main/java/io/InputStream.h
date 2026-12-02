#ifndef __INPUT_STREAM__
#define __INPUT_STREAM__

namespace java {

class InputStream {
  public:
    virtual int read() = 0;
    virtual int read(unsigned char *buffer, int offset, int length) = 0;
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

}

#endif
