#include <cstring>

#include "java/io/ByteArrayInputStream.h"
namespace java {

ByteArrayInputStream::ByteArrayInputStream(const unsigned char *buffer, int length):
    buf(buffer), pos(0), count(0), markedPosition(0)
{
    if ( buffer != nullptr && length > 0 ) {
        count = length;
    }
}

ByteArrayInputStream::ByteArrayInputStream(const unsigned char *buffer, int offset, int length):
    buf(buffer), pos(0), count(0), markedPosition(0)
{
    if ( buffer != nullptr && offset >= 0 && length > 0 ) {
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
    if ( buffer == nullptr || offset < 0 || length < 0 ) {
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
    std::memcpy(buffer + offset, buf + pos, static_cast<size_t>(n));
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
    pos += static_cast<int>(k);
    return k;
}

int
ByteArrayInputStream::available() {
    return count - pos;
}

bool
ByteArrayInputStream::markSupported() const {
    return true;
}

void
ByteArrayInputStream::mark(int /*readAheadLimit*/) {
    markedPosition = pos;
}

void
ByteArrayInputStream::reset() {
    pos = markedPosition;
}

}
