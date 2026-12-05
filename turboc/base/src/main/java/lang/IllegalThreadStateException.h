#ifndef __ILLEGAL_THREAD_STATE_EXCEPT__
#define __ILLEGAL_THREAD_STATE_EXCEPT__

#include "java/lang/IllegalArgumentException.h"

/**
Emulation of `java.lang.IllegalThreadStateException`.
*/
class IllegalThreadStateException : public IllegalArgumentException {
  public:
    IllegalThreadStateException() : IllegalArgumentException() {}
    IllegalThreadStateException(const String &message) : IllegalArgumentException(message) {}
    virtual ~IllegalThreadStateException() {}
};

#endif
