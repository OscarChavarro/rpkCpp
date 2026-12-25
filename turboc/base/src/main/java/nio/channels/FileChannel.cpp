#include <stdio.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "java/io/IOException.h"
#include "java/lang/IllegalArgumentException.h"
#include "java/nio/channels/FileChannel.h"

BOOLEAN
FileChannel::isOpen() const {
    return streamRef != NULL;
}

long
FileChannel::position() {
    if ( streamRef == NULL ) {
        throw IOException("Stream Closed");
    }
    const long here = ftell(streamRef);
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
    if ( streamRef == NULL ) {
        throw IOException("Stream Closed");
    }
    if ( fseek(streamRef, newPosition, SEEK_SET) != 0 ) {
        throw IOException("Illegal seek");
    }
    return this;
}

long
FileChannel::size() {
    const long here = position();
    if ( fseek(streamRef, 0, SEEK_END) != 0 ) {
        throw IOException("Illegal seek");
    }
    const long end = ftell(streamRef);
    fseek(streamRef, here, SEEK_SET);
    if ( end < 0 ) {
        throw IOException("Illegal seek");
    }
    return end;
}
