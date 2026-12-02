#ifndef __JAVA_FILE_DESCRIPTOR__
#define __JAVA_FILE_DESCRIPTOR__

namespace java {

/**
C++ port of `java.io.FileDescriptor`: the handle of a file, owned by the
stream that opened it. `valid` is true while the file is open. As VITRAL's
file streams do not throw `FileNotFoundException` from their constructors,
`getFD().valid()` is how a caller knows whether the file could be opened.
*/
class FileDescriptor {
  protected:
    bool open;

  public:
    FileDescriptor() : open(false) {}

    bool
    valid() const { return open; }
};

}

#endif
