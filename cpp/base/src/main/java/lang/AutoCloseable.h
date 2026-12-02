#ifndef __JAVA_AUTO_CLOSEABLE__
#define __JAVA_AUTO_CLOSEABLE__

namespace java {

/**
C++ port of `java.lang.AutoCloseable`.
*/
class AutoCloseable {
  public:
    virtual ~AutoCloseable() {}

    virtual void
    close() = 0;
};

}

#endif
