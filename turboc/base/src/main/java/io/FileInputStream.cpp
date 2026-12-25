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

FileInputStream::FileInputStream(const char *fileNameRef):
    stream(NULL)
{
    if ( fileNameRef != NULL && fileNameRef[0] != '\0' ) {
        const String platformName = File::toPlatformName(fileNameRef);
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
    /// BORROW: `stream`; valid in this function; never deleted here.
    FILE *fileHandleRef = stream;
    if ( fileHandleRef == NULL ) {
        return -1;
    }
    const int c = fgetc(fileHandleRef);
    if ( c == EOF && ferror(fileHandleRef) ) {
        clearerr(fileHandleRef);
        throw IOException("Read error");
    }
    return c;
}

int
FileInputStream::read(unsigned char *bufferRef, int offset, int length) {
    /// BORROW: `stream`; valid in this function; never deleted here.
    FILE *fileHandleRef = stream;
    if ( fileHandleRef == NULL ) {
        return -1;
    }
    if ( bufferRef == NULL || offset < 0 || length < 0 ) {
        return -1;
    }
    if ( length == 0 ) {
        return 0;
    }
    const int readCount = ((int)(fread(&bufferRef[offset], 1, ((size_t)(length)), fileHandleRef)));
    if ( readCount < length && ferror(fileHandleRef) ) {
        clearerr(fileHandleRef);
        throw IOException("Read error");
    }
    if ( readCount == 0 && feof(fileHandleRef) ) {
        return -1;
    }
    return readCount;
}

void
FileInputStream::close() {
    /// BORROW: `stream`; valid in this function; never deleted here.
    FILE *fileHandleRef = stream;
    if ( fileHandleRef == NULL ) {
        return;
    }
    stream = NULL;
    channel.setStream(NULL);
    fd.setValid(FALSE);
    fclose(fileHandleRef);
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
