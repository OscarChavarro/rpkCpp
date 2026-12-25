#ifndef __FILE_CHANNEL__
#define __FILE_CHANNEL__

#include <stdio.h>

#include "vsdk/toolkit/common/VSDK.h"

/**
C++ port of the positioning part of `java.nio.channels.FileChannel`: the
channel of a `FileInputStream`, `FileOutputStream` or `RandomAccessFile`
(`getChannel`), which owns it. Changing the channel position changes the
position of its stream, as in Java. The operations throw `IOException` when
the channel is closed or the operation fails.
*/
class FileChannel {
  private:
    FileChannel(const FileChannel &);
    FileChannel &operator=(const FileChannel &);

  protected:
    /// BORROW: C stream of the file stream that holds this channel; null once that one is closed;
    /// never closed here.
    FILE *streamRef;

    // As in Java, the channels are made by the file streams
    FileChannel() : streamRef(NULL) {}

  public:
    BOOLEAN
    isOpen() const;

    /**
    Current byte position.
    */
    long
    position();

    /**
    Moves to the byte `newPosition` (past the end is allowed, as in Java).
    @throws IllegalArgumentException when `newPosition` is negative
    */
    /// BORROW (return): this object; never deleted by the caller.
    FileChannel *
    position(long newPosition);

    /**
    Current size of the file in bytes.
    */
    long
    size();
};

#endif
