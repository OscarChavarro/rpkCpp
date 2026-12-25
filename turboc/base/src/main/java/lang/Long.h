#ifndef __LONG__
#define __LONG__

#include "java/lang/String.h"


class Long {
  public:
    static const long long MIN_VALUE;
    static const long long MAX_VALUE;

    /**
    Emulation of `Long.parseLong` (base 10).
    @param text text with an integer number, with an optional sign
    @return the number
    @throws NumberFormatException if the text is not an integer in range
    */
    static long long parseLong(const String& text);

    /**
    `parseLong` that reports an invalid text instead of throwing.
    C++ port note: returns false instead of throwing, for the code that
    must also run without exceptions (Turbo C++ 3.0)
    @param text text with an integer number, with an optional sign
    @param outValueRef the number, unchanged if the text is not valid
    @return false if the text is not an integer in range
    */
    /// BORROW: `outValueRef`: valid during the call; never deleted here.
    static BOOLEAN parseLong(const String& text, long long* outValueRef);
};


#endif
