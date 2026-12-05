#ifndef __IO_EXCEPTION__
#define __IO_EXCEPTION__

#include "java/lang/Exception.h"

/**
Emulation of `java.io.IOException`: thrown by the streams when a read, write,
flush, close or positioning operation fails.
*/
class IOException : public Exception {
  public:
    IOException() : Exception() {}
    explicit IOException(const String &message) : Exception(message) {}
    virtual ~IOException() {}
};

#endif
