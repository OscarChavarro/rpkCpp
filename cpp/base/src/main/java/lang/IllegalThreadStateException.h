#ifndef __JAVA_ILLEGAL_THREAD_STATE_EXCEPTION__
#define __JAVA_ILLEGAL_THREAD_STATE_EXCEPTION__

#include "java/lang/IllegalArgumentException.h"

namespace java {

/**
Emulation of `java.lang.IllegalThreadStateException`.
*/
class IllegalThreadStateException : public IllegalArgumentException {
  public:
    IllegalThreadStateException() : IllegalArgumentException() {}
    explicit IllegalThreadStateException(const String &message) : IllegalArgumentException(message) {}
    virtual ~IllegalThreadStateException() {}
};

}

#endif
