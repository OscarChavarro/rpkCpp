#ifndef __JAVA_PATH__
#define __JAVA_PATH__

#include "java/lang/String.h"

namespace java {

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

}

#endif
