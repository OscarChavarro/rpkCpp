#ifndef __FILE_INPUT_STREAM__
#define __FILE_INPUT_STREAM__

#include <cstdio>

#include "java/io/File.h"
#include "java/io/FileDescriptor.h"
#include "java/io/_FileDescriptorImpl.h"
#include "java/io/InputStream.h"
#include "java/nio/channels/FileChannel.h"
#include "java/nio/channels/_FileChannelImpl.h"
namespace java {

/**
C++ port of `java.io.FileInputStream`.
Deviation from Java: the constructor does not throw `FileNotFoundException`;
`getFD().valid()` tells whether the file could be opened, and a stream that
is not open reads as empty. Read errors throw `IOException`, as in Java.
*/
class FileInputStream : public InputStream {
  private:
    FILE *stream;
    _FileDescriptorImpl fd;
    _FileChannelImpl channel;

  public:
    explicit FileInputStream(const char *fileName);
    ~FileInputStream() override;

    int
    read() override;

    int
    read(unsigned char *buffer, int offset, int length) override;

    void
    close() override;

    void
    dispose() override;

    /**
    As Java: moves `count` bytes forward (backward when negative) and returns
    `count`; the position may end past the end of the file.
    @throws IOException when the position would be negative
    */
    long
    skip(long count) override;

    int
    available() override;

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
