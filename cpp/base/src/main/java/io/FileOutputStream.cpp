#include <cstdio>

#include "java/io/FileOutputStream.h"
#include "java/io/IOException.h"
namespace java {

FileOutputStream::FileOutputStream(const char *fileName):
    stream(nullptr), ownsStream(true)
{
    if ( fileName != nullptr && fileName[0] != '\0' ) {
        stream = std::fopen(fileName, "wb");
    }
    fd.setValid(stream != nullptr);
    channel.setStream(stream);
}

FileOutputStream::FileOutputStream(FILE *openStream):
    stream(openStream), ownsStream(false)
{
    fd.setValid(stream != nullptr);
    channel.setStream(stream);
}

FileOutputStream::~FileOutputStream() {
    closeQuietly();
}

void
FileOutputStream::write(int value) {
    FILE *fileHandle = stream;
    if ( fileHandle == nullptr ) {
        return;
    }
    if ( fputc(static_cast<unsigned char>(value & 0xFF), fileHandle) == EOF ) {
        std::clearerr(fileHandle);
        throw IOException("Write error");
    }
}

void
FileOutputStream::write(const unsigned char *buffer, int offset, int length) {
    FILE *fileHandle = stream;
    if ( fileHandle == nullptr || buffer == nullptr || offset < 0 || length < 0 ) {
        return;
    }
    if ( length == 0 ) {
        return;
    }
    if ( fwrite(buffer + offset, 1, static_cast<size_t>(length), fileHandle) != static_cast<size_t>(length) ) {
        std::clearerr(fileHandle);
        throw IOException("Write error");
    }
}

void
FileOutputStream::flush() {
    FILE *fileHandle = stream;
    if ( fileHandle == nullptr ) {
        return;
    }
    if ( fflush(fileHandle) != 0 ) {
        std::clearerr(fileHandle);
        throw IOException("Write error");
    }
}

void
FileOutputStream::close() {
    FILE *fileHandle = stream;
    if ( fileHandle == nullptr ) {
        return;
    }
    stream = nullptr;
    channel.setStream(nullptr);
    fd.setValid(false);
    if ( ownsStream ) {
        if ( std::fclose(fileHandle) != 0 ) {
            throw IOException("Write error");
        }
    }
    else if ( fflush(fileHandle) != 0 ) {
        std::clearerr(fileHandle);
        throw IOException("Write error");
    }
}

void
FileOutputStream::closeQuietly() {
    try {
        close();
    }
    catch ( const IOException & ) {
    }
}

void
FileOutputStream::dispose() {
    closeQuietly();
}

FileDescriptor &
FileOutputStream::getFD() {
    return fd;
}

FileChannel *
FileOutputStream::getChannel() {
    return &channel;
}

}
