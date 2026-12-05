#ifndef __FILE_DESCRIPTOR_IMPL__
#define __FILE_DESCRIPTOR_IMPL__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/io/FileDescriptor.h"

/**
The descriptor kept by a file stream (internal to `FileInputStream`,
`FileOutputStream` and `RandomAccessFile`), which marks it valid while the
file is open.
*/
class _FileDescriptorImpl : public FileDescriptor {
  public:
    void
    setValid(BOOLEAN isOpen)
    {
        open = isOpen;
    }
};

#endif
