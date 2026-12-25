#include <stddef.h>
#include "java/io/BufferedInputStream.h"

BufferedInputStream::BufferedInputStream(InputStream *inputStreamRef):
    inputStreamRef(inputStreamRef)
{
}

BufferedInputStream::~BufferedInputStream() {
    dispose();
}

int
BufferedInputStream::read() {
    if ( inputStreamRef == NULL ) {
        return -1;
    }
    return inputStreamRef->read();
}

int
BufferedInputStream::read(unsigned char *bufferRef, int offset, int length) {
    if ( inputStreamRef == NULL ) {
        return -1;
    }
    return inputStreamRef->read(bufferRef, offset, length);
}

void
BufferedInputStream::close() {
    dispose();
}

void
BufferedInputStream::dispose() {
    if ( inputStreamRef == NULL ) {
        return;
    }
    inputStreamRef->dispose();
    inputStreamRef = NULL;
}

