#include <string.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "java/io/ByteArrayInputStream.h"

const Class ByteArrayInputStream::CLASS = { "ByteArrayInputStream", &InputStream::CLASS };

const Class *
ByteArrayInputStream::getClass() const {
    return &CLASS;
}

ByteArrayInputStream::ByteArrayInputStream(const unsigned char *buffer, int length):
    buf(buffer), pos(0), count(0), markedPosition(0)
{
    if ( buffer != NULL && length > 0 ) {
        count = length;
    }
}

ByteArrayInputStream::ByteArrayInputStream(const unsigned char *buffer, int offset, int length):
    buf(buffer), pos(0), count(0), markedPosition(0)
{
    if ( buffer != NULL && offset >= 0 && length > 0 ) {
        count = offset + length;
        pos = offset;
        markedPosition = offset;
    }
}

ByteArrayInputStream::~ByteArrayInputStream() {
}

int
ByteArrayInputStream::read() {
    if ( pos >= count ) {
        return -1;
    }
    return buf[pos++] & 0xff;
}

int
ByteArrayInputStream::read(unsigned char *buffer, int offset, int length) {
    if ( buffer == NULL || offset < 0 || length < 0 ) {
        return -1;
    }
    if ( pos >= count ) {
        return -1;
    }
    int n = count - pos;
    if ( length < n ) {
        n = length;
    }
    if ( n <= 0 ) {
        return 0;
    }
    memcpy(buffer + offset, buf + pos, ((size_t)(n)));
    pos += n;
    return n;
}

void
ByteArrayInputStream::close() {
}

void
ByteArrayInputStream::dispose() {
}

long
ByteArrayInputStream::skip(long n) {
    long k = count - pos;
    if ( n < k ) {
        k = n < 0 ? 0 : n;
    }
    pos += ((int)(k));
    return k;
}

int
ByteArrayInputStream::available() {
    return count - pos;
}

BOOLEAN
ByteArrayInputStream::markSupported() const {
    return TRUE;
}

void
ByteArrayInputStream::mark(int /*readAheadLimit*/) {
    markedPosition = pos;
}

void
ByteArrayInputStream::reset() {
    pos = markedPosition;
}
