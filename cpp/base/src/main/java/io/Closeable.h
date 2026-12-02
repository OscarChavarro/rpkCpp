#ifndef __JAVA_CLOSEABLE__
#define __JAVA_CLOSEABLE__

#include "java/lang/AutoCloseable.h"

namespace java {

/**
C++ port of `java.io.Closeable`.
*/
class Closeable : public AutoCloseable {
  public:
    /**
    @throws IOException when the operation fails
    */
    void
    close() override = 0;
};

}

#endif
