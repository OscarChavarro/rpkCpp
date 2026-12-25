#ifndef __FILE_OUTPUT_STREAM__
#define __FILE_OUTPUT_STREAM__

#include <stdio.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "java/io/File.h"
#include "java/io/FileDescriptor.h"
#include "java/io/_FileDescriptorImpl.h"
#include "java/io/OutputStream.h"
#include "java/nio/channels/FileChannel.h"
#include "java/nio/channels/_FileChannelImpl.h"

/**
C++ port of `java.io.FileOutputStream`.
Deviation from Java: the constructor does not throw `FileNotFoundException`;
`getFD().valid()` tells whether the file could be opened, and writes to a
stream that is not open are ignored. Write, flush and close errors throw
`IOException`, as in Java (the destructor closes without throwing).
*/
class FileOutputStream : public OutputStream {
  private:
    /// OWN: C stream opened by the constructor with a file name, null for a wrapped stream (see
    /// `FileOutputStream(FILE*)`); closed with `fclose` in `close`.
    FILE *ownedStream;
    /// BORROW: C stream in use: `ownedStream` or the one of the caller, null when it is not open;
    /// never closed through this pointer.
    FILE *streamRef;
    _FileDescriptorImpl fd;
    _FileChannelImpl channel;

    BOOLEAN
    closeStream();

  public:
    static const Class CLASS;
    /// BORROW (return): address of `CLASS`; never deleted by the caller.
    virtual const Class *getClass() const;

    /// BORROW: `fileNameRef`: valid during the call; never deleted here.
    explicit FileOutputStream(const char *fileNameRef);

    /**
    Writes to a stream that is already open (as Java's `FileOutputStream`
    over the `FileDescriptor.out`/`err` of `System.out`/`err`), sharing its
    buffer and position with the C stdio functions that use it. The stream
    is not closed by this object.
    @param openStreamRef i.e. `stdout` or `stderr`
    */
    /// BORROW: `openStreamRef`: C stream of the caller, such as `stdout`; must outlive this object;
    /// never closed here.
    explicit FileOutputStream(FILE *openStreamRef);
    ~FileOutputStream();

    void
    write(int value);

    /// BORROW: `bufferRef`: valid during the call; never deleted here.
    void
    write(const unsigned char *bufferRef, int offset, int length);

    void
    flush();

    void
    close();

    void
    dispose();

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
    FileOutputStream(const FileOutputStream&);
    FileOutputStream& operator=(const FileOutputStream&);
};

#endif
