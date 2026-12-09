#ifndef __MGF_TOKEN_VALIDATOR__
#define __MGF_TOKEN_VALIDATOR__

#include "java/lang/String.h"

class _MgfTokenValidator {
  private:
    static bool isAsciiCode(int value);
    static bool isAsciiGraph(int value);
    static const char *skipInt(const char *text);
    static const char *skipFloat(const char *text);

  public:
    static bool isIntDelimited(const char *text, const char *delimiters);
    static bool isFloatDelimited(const char *text, const char *delimiters);
    static bool isFloat(const char *text);
    static bool isInt(const char *text);
    static bool isName(const char *text);
    static bool isFloat(const java::String &text);
    static bool isInt(const java::String &text);
    static bool isName(const java::String &text);
};

#endif
