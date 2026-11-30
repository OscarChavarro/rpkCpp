#ifndef __TOKEN_VALIDATION_CONTEXT__
#define __TOKEN_VALIDATION_CONTEXT__

#include "java/lang/String.h"
#include "vsdk/toolkit/common/VSDK.h"

class TokenValidationContext {
  public:
    static bool isIntDelimited(const char *text, const char *delimiters);
    static bool isFloatDelimited(const char *text, const char *delimiters);
    static bool isFloat(const char *text);
    static bool isInt(const char *text);
    static bool isName(const char *text);
    static bool isFloat(const String &text);
    static bool isInt(const String &text);
    static bool isName(const String &text);

  private:
    static bool isAsciiCode(int value);
    static bool isAsciiGraph(int value);
    static const char *skipInt(const char *text);
    static const char *skipFloat(const char *text);
};

#endif
