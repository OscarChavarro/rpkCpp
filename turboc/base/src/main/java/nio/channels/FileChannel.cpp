#include <stdio.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "java/io/IOException.h"
#include "java/lang/IllegalArgumentException.h"
#include "java/nio/channels/FileChannel.h"

BOOLEAN
FileChannel::isOpen() const {
    return stream != NULL;
}

long
FileChannel::position() {
    if ( stream == NULL ) {
        throw IOException("Stream Closed");
    }
    const long here = ftell(stream);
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
    if ( stream == NULL ) {
        throw IOException("Stream Closed");
    }
    if ( fseek(stream, newPosition, SEEK_SET) != 0 ) {
        throw IOException("Illegal seek");
    }
    return this;
}

long
FileChannel::size() {
    const long here = position();
    if ( fseek(stream, 0, SEEK_END) != 0 ) {
        throw IOException("Illegal seek");
    }
    const long end = ftell(stream);
    fseek(stream, here, SEEK_SET);
    if ( end < 0 ) {
        throw IOException("Illegal seek");
    }
    return end;
}
