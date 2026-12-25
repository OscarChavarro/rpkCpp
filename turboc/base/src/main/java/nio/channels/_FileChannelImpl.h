#ifndef __FILE_CHANNEL_IMPL__
#define __FILE_CHANNEL_IMPL__

#include <stdio.h>

#include "java/nio/channels/FileChannel.h"

/**
The channel of a file stream (internal to `FileInputStream`,
`FileOutputStream` and `RandomAccessFile`, as `sun.nio.ch.FileChannelImpl`
in the JDK), over the C stream of the file.
*/
class _FileChannelImpl : public FileChannel {
  public:
    /// BORROW: `fileStreamRef`: C stream of the file stream that holds this channel, or null; never
    /// closed here.
    void
    setStream(FILE *fileStreamRef)
    {
        streamRef = fileStreamRef;
    }
};

#endif
