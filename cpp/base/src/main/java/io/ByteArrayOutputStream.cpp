#include <cstdlib>
#include <cstring>

#include "java/io/ByteArrayOutputStream.h"
#include "java/lang/RuntimeException.h"
namespace java {

ByteArrayOutputStream::ByteArrayOutputStream():
    buf(nullptr), count(0), capacity(0)
{
    ensureCapacity(32);
}

ByteArrayOutputStream::ByteArrayOutputStream(int initialSize):
    buf(nullptr), count(0), capacity(0)
{
    ensureCapacity(initialSize > 0 ? initialSize : 1);
}

ByteArrayOutputStream::~ByteArrayOutputStream() {
    std::free(buf);
    buf = nullptr;
}

bool
ByteArrayOutputStream::ensureCapacity(int minimumCapacity) {
    if ( minimumCapacity <= capacity ) {
        return true;
    }
    int newCapacity = capacity > 0 ? capacity : 32;
    while ( newCapacity < minimumCapacity ) {
        if ( newCapacity > 0x3fffffff ) {
            newCapacity = minimumCapacity;
            break;
        }
        newCapacity *= 2;
    }
    unsigned char *grown = static_cast<unsigned char *>(std::realloc(buf, static_cast<size_t>(newCapacity)));
    if ( grown == nullptr ) {
        throw RuntimeException("ByteArrayOutputStream: out of memory");
    }
    buf = grown;
    capacity = newCapacity;
    return true;
}

void
ByteArrayOutputStream::write(int value) {
    if ( !ensureCapacity(count + 1) ) {
        return;
    }
    buf[count++] = static_cast<unsigned char>(value & 0xff);
}

void
ByteArrayOutputStream::write(const unsigned char *buffer, int offset, int length) {
    if ( buffer == nullptr || offset < 0 || length <= 0 ) {
        return;
    }
    if ( !ensureCapacity(count + length) ) {
        return;
    }
    std::memcpy(buf + count, buffer + offset, static_cast<size_t>(length));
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

}
