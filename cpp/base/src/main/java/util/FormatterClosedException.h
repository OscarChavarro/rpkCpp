#ifndef __JAVA_FORMATTER_CLOSED_EXCEPTION__
#define __JAVA_FORMATTER_CLOSED_EXCEPTION__

#include "java/lang/IllegalStateException.h"

namespace java {

/**
Emulation of `java.util.FormatterClosedException`.
*/
class FormatterClosedException : public IllegalStateException {
  public:
    FormatterClosedException() : IllegalStateException() {}
    virtual ~FormatterClosedException() {}
};

}

#endif
