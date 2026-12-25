#include <limits.h>
#include <stdlib.h>
#include <string.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "java/io/ByteArrayOutputStream.h"
#include "java/lang/RuntimeException.h"

const Class ByteArrayOutputStream::CLASS = { "ByteArrayOutputStream", &OutputStream::CLASS };

const Class *
ByteArrayOutputStream::getClass() const {
    return &CLASS;
}

ByteArrayOutputStream::ByteArrayOutputStream():
    buf(NULL), count(0), capacity(0)
{
    ensureCapacity(32);
}

ByteArrayOutputStream::ByteArrayOutputStream(int initialSize):
    buf(NULL), count(0), capacity(0)
{
    ensureCapacity(initialSize > 0 ? initialSize : 1);
}

ByteArrayOutputStream::~ByteArrayOutputStream() {
    free(buf);
    buf = NULL;
}

BOOLEAN
ByteArrayOutputStream::ensureCapacity(int minimumCapacity) {
    if ( minimumCapacity <= capacity ) {
        return TRUE;
    }
    int newCapacity = capacity > 0 ? capacity : 32;
    while ( newCapacity < minimumCapacity ) {
        if ( newCapacity > INT_MAX / 2 ) {
            newCapacity = minimumCapacity;
            break;
        }
        newCapacity *= 2;
    }
    // Without realloc, that the C library of the 286 programs does not have
    /// OWN: handed to `buf`.
    unsigned char *grown = ((unsigned char *)(malloc(((size_t)(newCapacity)))));
    if ( grown == NULL ) {
        throw RuntimeException("ByteArrayOutputStream: out of memory");
    }
    if ( buf != NULL ) {
        memcpy(grown, buf, ((size_t)(count)));
        free(buf);
    }
    buf = grown;
    capacity = newCapacity;
    return TRUE;
}

void
ByteArrayOutputStream::write(int value) {
    if ( !ensureCapacity(count + 1) ) {
        return;
    }
    buf[count++] = ((unsigned char)(value & 0xff));
}

void
ByteArrayOutputStream::write(const unsigned char *bufferRef, int offset, int length) {
    if ( bufferRef == NULL || offset < 0 || length <= 0 ) {
        return;
    }
    if ( !ensureCapacity(count + length) ) {
        return;
    }
    memcpy(buf + count, bufferRef + offset, ((size_t)(length)));
    count += length;
}

void
ByteArrayOutputStream::flush() {
}

void
ByteArrayOutputStream::close() {
}

void
ByteArrayOutputStream::dispose() {
}

int
ByteArrayOutputStream::size() const {
    return count;
}

const unsigned char *
ByteArrayOutputStream::toByteArray() const {
    return buf;
}

void
ByteArrayOutputStream::reset() {
    count = 0;
}
