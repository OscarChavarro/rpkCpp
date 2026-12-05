#include <limits.h>
#include <stdio.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "java/io/File.h"
#include "java/io/FileInputStream.h"
#include "java/io/IOException.h"

const Class FileInputStream::CLASS = { "FileInputStream", &InputStream::CLASS };

const Class *
FileInputStream::getClass() const {
    return &CLASS;
}

FileInputStream::FileInputStream(const char *fileName):
    stream(NULL)
{
    if ( fileName != NULL && fileName[0] != '\0' ) {
        const String platformName = File::toPlatformName(fileName);
        stream = fopen(platformName.c_str(), "rb");
    }
    fd.setValid(stream != NULL);
    channel.setStream(stream);
}

FileInputStream::~FileInputStream() {
    dispose();
}

int
FileInputStream::read() {
    FILE *fileHandle = stream;
    if ( fileHandle == NULL ) {
        return -1;
    }
    const int c = fgetc(fileHandle);
    if ( c == EOF && ferror(fileHandle) ) {
        clearerr(fileHandle);
        throw IOException("Read error");
    }
    return c;
}

int
FileInputStream::read(unsigned char *buffer, int offset, int length) {
    FILE *fileHandle = stream;
    if ( fileHandle == NULL ) {
        return -1;
    }
    if ( buffer == NULL || offset < 0 || length < 0 ) {
        return -1;
    }
    if ( length == 0 ) {
        return 0;
    }
    const int readCount = ((int)(fread(&buffer[offset], 1, ((size_t)(length)), fileHandle)));
    if ( readCount < length && ferror(fileHandle) ) {
        clearerr(fileHandle);
        throw IOException("Read error");
    }
    if ( readCount == 0 && feof(fileHandle) ) {
        return -1;
    }
    return readCount;
}

void
FileInputStream::close() {
    FILE *fileHandle = stream;
    if ( fileHandle == NULL ) {
        return;
    }
    stream = NULL;
    channel.setStream(NULL);
    fd.setValid(FALSE);
    fclose(fileHandle);
}

void
FileInputStream::dispose() {
    close();
}

long
FileInputStream::skip(long count) {
    if ( stream == NULL ) {
        return 0;
    }
    const long here = channel.position();
    if ( here + count < 0 ) {
        throw IOException("Negative seek offset");
    }
    channel.position(here + count);
    return count;
}

int
FileInputStream::available() {
    if ( stream == NULL ) {
        return 0;
    }
    const long here = channel.position();
    const long end = channel.size();
    if ( end <= here ) {
        return 0;
    }
    const long left = end - here;
    return left > ((long)(INT_MAX)) ? INT_MAX : ((int)(left));
}

FileDescriptor &
FileInputStream::getFD() {
    return fd;
}

FileChannel *
FileInputStream::getChannel() {
    return &channel;
}
