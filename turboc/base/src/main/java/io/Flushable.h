#ifndef __FLUSHABLE__
#define __FLUSHABLE__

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

#endif
