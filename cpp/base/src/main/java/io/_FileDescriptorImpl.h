#ifndef __JAVA_FILE_DESCRIPTOR_IMPL__
#define __JAVA_FILE_DESCRIPTOR_IMPL__

#include "java/io/FileDescriptor.h"

namespace java {

/**
The descriptor kept by a file stream (internal to `FileInputStream`,
`FileOutputStream` and `RandomAccessFile`), which marks it valid while the
file is open.
*/
class _FileDescriptorImpl : public FileDescriptor {
  public:
    void
    setValid(bool isOpen)
    {
        open = isOpen;
    }
};

}

#endif
