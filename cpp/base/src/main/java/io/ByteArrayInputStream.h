#ifndef __BYTE_ARRAY_INPUT_STREAM__
#define __BYTE_ARRAY_INPUT_STREAM__

#include "java/io/InputStream.h"

namespace java {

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
    ByteArrayInputStream(const unsigned char *buffer, int length);
    ByteArrayInputStream(const unsigned char *buffer, int offset, int length);
    ~ByteArrayInputStream() override;

    int
    read() override;

    int
    read(unsigned char *buffer, int offset, int length) override;

    /**
    As in Java, closing has no effect: the bytes can still be read.
    */
    void
    close() override;

    void
    dispose() override;

    long
    skip(long count) override;

    int
    available() override;

    bool
    markSupported() const;

    void
    mark(int readAheadLimit);

    void
    reset();



};

}

#endif
