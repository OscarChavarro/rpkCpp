#include <stddef.h>
#include "java/io/BufferedOutputStream.h"

BufferedOutputStream::BufferedOutputStream(OutputStream *outputStreamRef):
    outputStreamRef(outputStreamRef)
{
}

BufferedOutputStream::~BufferedOutputStream() {
    dispose();
}

void
BufferedOutputStream::write(int value) {
    if (outputStreamRef == NULL) {
        return;
    }
    outputStreamRef->write(value);
}

void
BufferedOutputStream::write(const unsigned char *bufferRef, int offset, int length) {
    if (outputStreamRef == NULL) {
        return;
    }
    outputStreamRef->write(bufferRef, offset, length);
}

void
BufferedOutputStream::flush() {
    if (outputStreamRef == NULL) {
        return;
    }
    outputStreamRef->flush();
}

void
BufferedOutputStream::close() {
    dispose();
}

void
BufferedOutputStream::dispose() {
    if (outputStreamRef == NULL) {
        return;
    }
    outputStreamRef->dispose();
    outputStreamRef = NULL;
}

