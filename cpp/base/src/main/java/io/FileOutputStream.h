#ifndef __FILE_OUTPUT_STREAM__
#define __FILE_OUTPUT_STREAM__

#include <cstdio>

#include "java/io/File.h"
#include "java/io/FileDescriptor.h"
#include "java/io/_FileDescriptorImpl.h"
#include "java/io/OutputStream.h"
#include "java/nio/channels/FileChannel.h"
#include "java/nio/channels/_FileChannelImpl.h"
namespace java {

/**
C++ port of `java.io.FileOutputStream`.
Deviation from Java: the constructor does not throw `FileNotFoundException`;
`getFD().valid()` tells whether the file could be opened, and writes to a
stream that is not open are ignored. Write, flush and close errors throw
`IOException`, as in Java (the destructor closes without throwing).
*/
class FileOutputStream : public OutputStream {
  private:
    FILE *stream;
    /// False for a wrapped stream (see `FileOutputStream(FILE*)`)
    bool ownsStream;
    _FileDescriptorImpl fd;
    _FileChannelImpl channel;

    void
    closeQuietly();

  public:
    explicit FileOutputStream(const char *fileName);

    /**
    Writes to a stream that is already open (as Java's `FileOutputStream`
    over the `FileDescriptor.out`/`err` of `System.out`/`err`), sharing its
    buffer and position with the C stdio functions that use it. The stream
    is not closed by this object.
    @param openStream i.e. `stdout` or `stderr`
    */
    explicit FileOutputStream(FILE *openStream);
    ~FileOutputStream() override;

    void
    write(int value) override;

    void
    write(const unsigned char *buffer, int offset, int length) override;

    void
    flush() override;

    void
    close() override;

    void
    dispose() override;

    FileDescriptor &
    getFD();

    /**
    The channel of this stream (owned by it), to know or change the position
    and to know the size of the file.
    */
    FileChannel *
    getChannel();
};

}

#endif
