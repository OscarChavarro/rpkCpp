#ifndef __UNSUPPORTED_OPERATION_EXC__
#define __UNSUPPORTED_OPERATION_EXC__

#include "java/lang/RuntimeException.h"

/**
Emulation of `java.lang.UnsupportedOperationException`.
*/
class UnsupportedOperationException : public RuntimeException {
  public:
    UnsupportedOperationException() : RuntimeException() {}
    UnsupportedOperationException(const String &message) : RuntimeException(message) {}
    virtual ~UnsupportedOperationException() {}
};

#endif
