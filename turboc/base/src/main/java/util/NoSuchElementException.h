#ifndef __NO_SUCH_ELEMENT_EXCEPTION__
#define __NO_SUCH_ELEMENT_EXCEPTION__

#include "java/lang/RuntimeException.h"

/**
Emulation of `java.util.NoSuchElementException`.
*/
class NoSuchElementException : public RuntimeException {
  public:
    NoSuchElementException() : RuntimeException() {}
    NoSuchElementException(const String &message) : RuntimeException(message) {}
    virtual ~NoSuchElementException() {}
};

#endif
