#ifndef __JAVA_C_FORMATTER__
#define __JAVA_C_FORMATTER__

#include <cstdarg>

#include "java/lang/String.h"

namespace java {

/**
C `printf` formatting (internal to `String.format`, `Formatter` and
`PrintStream.printf`, which take C format strings).
*/
class _CFormatter {
  public:
    /**
    As `vsnprintf`.
    @return the length of the whole formatted text, or -1 on errors
    */
    static int vformat(char *buffer, int bufferSize, const char *format, va_list arguments);

    /**
    @return the formatted text (empty on errors)
    */
    static String toString(const char *format, va_list arguments);

  private:
    _CFormatter();
};

}

#endif
