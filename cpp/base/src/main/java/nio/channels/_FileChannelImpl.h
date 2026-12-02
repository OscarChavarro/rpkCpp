#ifndef __JAVA_FILE_CHANNEL_IMPL__
#define __JAVA_FILE_CHANNEL_IMPL__

#include <cstdio>

#include "java/nio/channels/FileChannel.h"

namespace java {

/**
The channel of a file stream (internal to `FileInputStream`,
`FileOutputStream` and `RandomAccessFile`, as `sun.nio.ch.FileChannelImpl`
in the JDK), over the C stream of the file.
*/
class _FileChannelImpl : public FileChannel {
  public:
    void
    setStream(FILE *fileStream)
    {
        stream = fileStream;
    }
};

}

#endif
