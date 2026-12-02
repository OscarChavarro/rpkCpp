#ifndef __JAVA_FLUSHABLE__
#define __JAVA_FLUSHABLE__

namespace java {

/**
C++ port of `java.io.Flushable`.
*/
class Flushable {
  public:
    virtual ~Flushable() {}

    /**
    @throws IOException when the operation fails
    */
    virtual void
    flush() = 0;
};

}

#endif
