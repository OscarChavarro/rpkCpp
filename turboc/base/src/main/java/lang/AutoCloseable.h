#ifndef __AUTO_CLOSEABLE__
#define __AUTO_CLOSEABLE__

/**
C++ port of `java.lang.AutoCloseable`.
*/
class AutoCloseable {
  public:
    virtual ~AutoCloseable() {}

    virtual void
    close() = 0;
};

#endif
