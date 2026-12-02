#include <cstdio>

#include "java/io/IOException.h"
#include "java/lang/IllegalArgumentException.h"
#include "java/nio/channels/FileChannel.h"

namespace java {

bool
FileChannel::isOpen() const {
    return stream != nullptr;
}

long
FileChannel::position() {
    if ( stream == nullptr ) {
        throw IOException("Stream Closed");
    }
    const long here = std::ftell(stream);
    if ( here < 0 ) {
        throw IOException("Illegal seek");
    }
    return here;
}

FileChannel *
FileChannel::position(long newPosition) {
    if ( newPosition < 0 ) {
        throw IllegalArgumentException("Negative position");
    }
    if ( stream == nullptr ) {
        throw IOException("Stream Closed");
    }
    if ( std::fseek(stream, newPosition, SEEK_SET) != 0 ) {
        throw IOException("Illegal seek");
    }
    return this;
}

long
FileChannel::size() {
    const long here = position();
    if ( std::fseek(stream, 0, SEEK_END) != 0 ) {
        throw IOException("Illegal seek");
    }
    const long end = std::ftell(stream);
    std::fseek(stream, here, SEEK_SET);
    if ( end < 0 ) {
        throw IOException("Illegal seek");
    }
    return end;
}

}
