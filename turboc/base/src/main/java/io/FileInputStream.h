#ifndef __FILE_INPUT_STREAM__
#define __FILE_INPUT_STREAM__

#include <stdio.h>

#include "java/io/File.h"
#include "java/io/FileDescriptor.h"
#include "java/io/_FileDescriptorImpl.h"
#include "java/io/InputStream.h"
#include "java/nio/channels/FileChannel.h"
#include "java/nio/channels/_FileChannelImpl.h"

/**
C++ port of `java.io.FileInputStream`.
Deviation from Java: the constructor does not throw `FileNotFoundException`;
`getFD().valid()` tells whether the file could be opened, and a stream that
is not open reads as empty. Read errors throw `IOException`, as in Java.
*/
class FileInputStream : public InputStream {
  private:
    /// OWN: C stream opened by this object; closed with `fclose` in `close`, called by the
    /// destructor.
    FILE *stream;
    _FileDescriptorImpl fd;
    _FileChannelImpl channel;

  public:
    static const Class CLASS;
    /// BORROW (return): address of `CLASS`; never deleted by the caller.
    virtual const Class *getClass() const;

    /// BORROW: `fileNameRef`: valid during the call; never deleted here.
    explicit FileInputStream(const char *fileNameRef);
    ~FileInputStream();

    int
    read();

    /// BORROW: `bufferRef`: valid during the call; never deleted here.
    int
    read(unsigned char *bufferRef, int offset, int length);

    void
    close();

    void
    dispose();

    /**
    As Java: moves `count` bytes forward (backward when negative) and returns
    `count`; the position may end past the end of the file.
    @throws IOException when the position would be negative
    */
    long
    skip(long count);

    int
    available();

    FileDescriptor &
    getFD();

    /**
    The channel of this stream (owned by it), to know or change the position
    and to know the size of the file.
    */
    /// BORROW (return): channel inside this object; valid while it lives; never deleted by the
    /// caller.
    FileChannel *
    getChannel();
private:
    // Not copyable: declared and not defined
    FileInputStream(const FileInputStream&);
    FileInputStream& operator=(const FileInputStream&);
};

#endif
