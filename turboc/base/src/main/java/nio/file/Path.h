#ifndef __PATH__
#define __PATH__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"

/**
C++ port of `java.nio.file.Path`: the name of a file, without repeated or
trailing separators. It is obtained with `of` or with `File::toPath`.
*/
class Path {
  private:
    String path;

    explicit Path(const String &normalizedPath);

  public:
    static Path
    of(const String &first);

    String
    toString() const;
};

#endif
