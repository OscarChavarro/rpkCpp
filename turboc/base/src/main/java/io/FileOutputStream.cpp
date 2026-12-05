#include <stdio.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "java/io/File.h"
#include "java/io/FileOutputStream.h"
#include "java/io/IOException.h"

const Class FileOutputStream::CLASS = { "FileOutputStream", &OutputStream::CLASS };

const Class *
FileOutputStream::getClass() const {
    return &CLASS;
}

FileOutputStream::FileOutputStream(const char *fileName):
    stream(NULL), ownsStream(TRUE)
{
    if ( fileName != NULL && fileName[0] != '\0' ) {
        const String platformName = File::toPlatformName(fileName);
        stream = fopen(platformName.c_str(), "wb");
    }
    fd.setValid(stream != NULL);
    channel.setStream(stream);
}

FileOutputStream::FileOutputStream(FILE *openStream):
    stream(openStream), ownsStream(FALSE)
{
    fd.setValid(stream != NULL);
    channel.setStream(stream);
}

FileOutputStream::~FileOutputStream() {
    closeStream();
}

void
FileOutputStream::write(int value) {
    FILE *fileHandle = stream;
    if ( fileHandle == NULL ) {
        return;
    }
    if ( fputc(((unsigned char)(value & 0xFF)), fileHandle) == EOF ) {
        clearerr(fileHandle);
        throw IOException("Write error");
    }
}

void
FileOutputStream::write(const unsigned char *buffer, int offset, int length) {
    FILE *fileHandle = stream;
    if ( fileHandle == NULL || buffer == NULL || offset < 0 || length < 0 ) {
        return;
    }
    if ( length == 0 ) {
        return;
    }
    if ( fwrite(buffer + offset, 1, ((size_t)(length)), fileHandle) != ((size_t)(length)) ) {
        clearerr(fileHandle);
        throw IOException("Write error");
    }
}

void
FileOutputStream::flush() {
    FILE *fileHandle = stream;
    if ( fileHandle == NULL ) {
        return;
    }
    if ( fflush(fileHandle) != 0 ) {
        clearerr(fileHandle);
        throw IOException("Write error");
    }
}

/**
Closes the stream without throwing, so that the destructor also works where
a `throw` ends the program (VSDK_WITHOUT_EXCEPTIONS).
@return false if its last bytes could not be written
*/
BOOLEAN
FileOutputStream::closeStream() {
    FILE *fileHandle = stream;
    if ( fileHandle == NULL ) {
        return TRUE;
    }
    stream = NULL;
    channel.setStream(NULL);
    fd.setValid(FALSE);
    if ( ownsStream ) {
        return fclose(fileHandle) == 0;
    }
    if ( fflush(fileHandle) != 0 ) {
        clearerr(fileHandle);
        return FALSE;
    }
    return TRUE;
}

void
FileOutputStream::close() {
    if ( !closeStream() ) {
        throw IOException("Write error");
    }
}

void
FileOutputStream::dispose() {
    closeStream();
}

FileDescriptor &
FileOutputStream::getFD() {
    return fd;
}

FileChannel *
FileOutputStream::getChannel() {
    return &channel;
}
