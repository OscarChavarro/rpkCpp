#ifndef __FORMATTER_CLOSED_EXCEPTION__
#define __FORMATTER_CLOSED_EXCEPTION__

#include "java/lang/IllegalStateException.h"

/**
Emulation of `java.util.FormatterClosedException`.
*/
class FormatterClosedException : public IllegalStateException {
  public:
    FormatterClosedException() : IllegalStateException() {}
    virtual ~FormatterClosedException() {}
};

#endif
