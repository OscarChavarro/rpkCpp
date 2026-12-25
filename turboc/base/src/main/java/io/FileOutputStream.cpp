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

FileOutputStream::FileOutputStream(const char *fileNameRef):
    ownedStream(NULL), streamRef(NULL)
{
    if ( fileNameRef != NULL && fileNameRef[0] != '\0' ) {
        const String platformName = File::toPlatformName(fileNameRef);
        ownedStream = fopen(platformName.c_str(), "wb");
        streamRef = ownedStream;
    }
    fd.setValid(streamRef != NULL);
    channel.setStream(streamRef);
}

FileOutputStream::FileOutputStream(FILE *openStreamRef):
    ownedStream(NULL), streamRef(openStreamRef)
{
    fd.setValid(streamRef != NULL);
    channel.setStream(streamRef);
}

FileOutputStream::~FileOutputStream() {
    closeStream();
}

void
FileOutputStream::write(int value) {
    /// BORROW: `streamRef`; valid in this function; never deleted here.
    FILE *fileHandleRef = streamRef;
    if ( fileHandleRef == NULL ) {
        return;
    }
    if ( fputc(((unsigned char)(value & 0xFF)), fileHandleRef) == EOF ) {
        clearerr(fileHandleRef);
        throw IOException("Write error");
    }
}

void
FileOutputStream::write(const unsigned char *bufferRef, int offset, int length) {
    /// BORROW: `streamRef`; valid in this function; never deleted here.
    FILE *fileHandleRef = streamRef;
    if ( fileHandleRef == NULL || bufferRef == NULL || offset < 0 || length < 0 ) {
        return;
    }
    if ( length == 0 ) {
        return;
    }
    if ( fwrite(bufferRef + offset, 1, ((size_t)(length)), fileHandleRef) != ((size_t)(length)) ) {
        clearerr(fileHandleRef);
        throw IOException("Write error");
    }
}

void
FileOutputStream::flush() {
    /// BORROW: `streamRef`; valid in this function; never deleted here.
    FILE *fileHandleRef = streamRef;
    if ( fileHandleRef == NULL ) {
        return;
    }
    if ( fflush(fileHandleRef) != 0 ) {
        clearerr(fileHandleRef);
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
    /// BORROW: `streamRef`; valid in this function; never deleted here.
    FILE *fileHandleRef = streamRef;
    if ( fileHandleRef == NULL ) {
        return TRUE;
    }
    /// OWN: the C stream to close, null when it is of the caller; closed in this function.
    FILE *closingOwned = ownedStream;
    ownedStream = NULL;
    streamRef = NULL;
    channel.setStream(NULL);
    fd.setValid(FALSE);
    if ( closingOwned != NULL ) {
        return fclose(closingOwned) == 0;
    }
    if ( fflush(fileHandleRef) != 0 ) {
        clearerr(fileHandleRef);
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
