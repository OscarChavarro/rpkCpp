#ifndef __JAVA_NO_SUCH_ELEMENT_EXCEPTION__
#define __JAVA_NO_SUCH_ELEMENT_EXCEPTION__

#include "java/lang/RuntimeException.h"

namespace java {

/**
Emulation of `java.util.NoSuchElementException`.
*/
class NoSuchElementException : public RuntimeException {
  public:
    NoSuchElementException() : RuntimeException() {}
    explicit NoSuchElementException(const String &message) : RuntimeException(message) {}
    virtual ~NoSuchElementException() {}
};

}

#endif
