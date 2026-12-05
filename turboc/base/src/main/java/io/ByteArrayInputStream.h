#ifndef __BYTE_ARRAY_INPUT_STREAM__
#define __BYTE_ARRAY_INPUT_STREAM__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/io/InputStream.h"

/**
C++ port of `java.io.ByteArrayInputStream`. As in Java, the stream reads the
given array without copying it: the caller keeps the ownership of the bytes,
which must outlive the stream.
*/
class ByteArrayInputStream : public InputStream {
  protected:
    // The protected fields of Java's class: the bytes, the index of the next
    // byte, one past the last byte that can be read, and the marked index
    // (Java's `mark`, renamed because C++ can not give a field and a method
    // the same name).
    const unsigned char *buf;
    int pos;
    int count;
    int markedPosition;

  public:
    static const Class CLASS;
    virtual const Class *getClass() const;

    ByteArrayInputStream(const unsigned char *buffer, int length);
    ByteArrayInputStream(const unsigned char *buffer, int offset, int length);
    ~ByteArrayInputStream();

    int
    read();

    int
    read(unsigned char *buffer, int offset, int length);

    /**
    As in Java, closing has no effect: the bytes can still be read.
    */
    void
    close();

    void
    dispose();

    long
    skip(long count);

    int
    available();

    BOOLEAN
    markSupported() const;

    void
    mark(int readAheadLimit);

    void
    reset();
};

#endif
