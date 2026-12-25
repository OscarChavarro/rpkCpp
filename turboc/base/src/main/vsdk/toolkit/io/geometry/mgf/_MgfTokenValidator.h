#ifndef __MGF_TOKEN_VALIDATOR__
#define __MGF_TOKEN_VALIDATOR__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"

class _MgfTokenValidator {
  private:
    static BOOLEAN isAsciiCode(int value);
    static BOOLEAN isAsciiGraph(int value);
    /// BORROW: `textRef`: valid during the call; never deleted here.
    /// BORROW (return): position inside the text given; null when it is not a number.
    static const char *skipInt(const char *textRef);
    /// BORROW: `textRef`: valid during the call; never deleted here.
    /// BORROW (return): position inside the text given; null when it is not a number.
    static const char *skipFloat(const char *textRef);

  public:
    /// BORROW: `textRef`, `delimitersRef`: valid during the call; never deleted here.
    static BOOLEAN isIntDelimited(const char *textRef, const char *delimitersRef);
    /// BORROW: `textRef`, `delimitersRef`: valid during the call; never deleted here.
    static BOOLEAN isFloatDelimited(const char *textRef, const char *delimitersRef);
    /// BORROW: `textRef`: valid during the call; never deleted here.
    static BOOLEAN isFloat(const char *textRef);
    /// BORROW: `textRef`: valid during the call; never deleted here.
    static BOOLEAN isInt(const char *textRef);
    /// BORROW: `textRef`: valid during the call; never deleted here.
    static BOOLEAN isName(const char *textRef);
    static BOOLEAN isFloat(const String &text);
    static BOOLEAN isInt(const String &text);
    static BOOLEAN isName(const String &text);
};

#endif
