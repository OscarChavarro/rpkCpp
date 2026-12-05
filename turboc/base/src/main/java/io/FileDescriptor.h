#ifndef __FILE_DESCRIPTOR__
#define __FILE_DESCRIPTOR__

#include "vsdk/toolkit/common/VSDK.h"

/**
C++ port of `java.io.FileDescriptor`: the handle of a file, owned by the
stream that opened it. `valid` is true while the file is open. As VITRAL's
file streams do not throw `FileNotFoundException` from their constructors,
`getFD().valid()` is how a caller knows whether the file could be opened.
*/
class FileDescriptor {
  protected:
    BOOLEAN open;

  public:
    FileDescriptor() : open(FALSE) {}

    BOOLEAN
    valid() const { return open; }
};

#endif
