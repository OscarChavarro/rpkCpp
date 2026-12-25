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
    /// BORROW: `bufferRef`, `formatRef`: valid during the call; never deleted here.
    static int vformat(char *bufferRef, int bufferSize, const char *formatRef, va_list arguments);

    /**
    @return the formatted text (empty on errors)
    */
    /// BORROW: `formatRef`: valid during the call; never deleted here.
    static String toString(const char *formatRef, va_list arguments);

  private:
    _CFormatter();
};

#endif
