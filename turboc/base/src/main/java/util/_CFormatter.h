#ifndef __C_FORMATTER__
#define __C_FORMATTER__

#include <stdarg.h>

#include "java/lang/String.h"

/**
C `printf` formatting (internal to `Formatter` and `PrintStream.printf`,
which take C format strings).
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

#endif
