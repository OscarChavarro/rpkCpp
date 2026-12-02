#ifndef __BYTE_ARRAY_OUTPUT_STREAM__
#define __BYTE_ARRAY_OUTPUT_STREAM__

#include "java/io/OutputStream.h"

namespace java {

/**
C++ port of `java.io.ByteArrayOutputStream`: the written bytes are kept in a
buffer that grows as needed.

Deviations from Java: `toByteArray` gives the internal buffer instead of a
copy; it is valid until the next write, `reset` or the destruction of the
stream. When the buffer can not grow, a write throws `RuntimeException`
(Java throws `OutOfMemoryError`).
*/
class ByteArrayOutputStream : public OutputStream {
  protected:
    // The protected fields of Java's class: the buffer and the number of
    // bytes written in it.
    unsigned char *buf;
    int count;

  private:
    int capacity;

    bool
    ensureCapacity(int minimumCapacity);

  public:
    ByteArrayOutputStream();
    explicit ByteArrayOutputStream(int initialSize);
    ~ByteArrayOutputStream() override;

    void
    write(int value) override;

    void
    write(const unsigned char *buffer, int offset, int length) override;

    void
    flush() override;

    /**
    As in Java, closing has no effect: the bytes stay available.
    */
    void
    close() override;

    void
    dispose() override;

    int
    size() const;

    const unsigned char *
    toByteArray() const;

    void
    reset();


};

}

#endif
