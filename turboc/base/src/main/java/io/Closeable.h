#ifndef __CLOSEABLE__
#define __CLOSEABLE__

#include "java/lang/AutoCloseable.h"

/**
C++ port of `java.io.Closeable`.
*/
class Closeable : public AutoCloseable {
  public:
    /**
    @throws IOException when the operation fails
    */
    virtual void
    close() = 0;
};

#endif
