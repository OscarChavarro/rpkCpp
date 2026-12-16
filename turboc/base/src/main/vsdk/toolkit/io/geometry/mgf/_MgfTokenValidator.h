#ifndef __MGF_TOKEN_VALIDATOR__
#define __MGF_TOKEN_VALIDATOR__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"

class _MgfTokenValidator {
  private:
    static BOOLEAN isAsciiCode(int value);
    static BOOLEAN isAsciiGraph(int value);
    static const char *skipInt(const char *text);
    static const char *skipFloat(const char *text);

  public:
    static BOOLEAN isIntDelimited(const char *text, const char *delimiters);
    static BOOLEAN isFloatDelimited(const char *text, const char *delimiters);
    static BOOLEAN isFloat(const char *text);
    static BOOLEAN isInt(const char *text);
    static BOOLEAN isName(const char *text);
    static BOOLEAN isFloat(const String &text);
    static BOOLEAN isInt(const String &text);
    static BOOLEAN isName(const String &text);
};

#endif
