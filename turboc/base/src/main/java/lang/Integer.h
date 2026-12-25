#ifndef __INTEGER__
#define __INTEGER__

#include "java/lang/String.h"


class Integer {
  public:
    static const int MIN_VALUE;
    static const int MAX_VALUE;

    /**
    Emulation of `Integer.parseInt` (base 10).
    @param text text with an integer number, with an optional sign
    @return the number
    @throws NumberFormatException if the text is not an integer in range
    */
    static int parseInt(const String& text);

    /**
    `parseInt` that reports an invalid text instead of throwing.
    C++ port note: returns false instead of throwing, for the code that
    must also run without exceptions (Turbo C++ 3.0)
    @param text text with an integer number, with an optional sign
    @param outValueRef the number, unchanged if the text is not valid
    @return false if the text is not an integer in range
    */
    /// BORROW: `outValueRef`: valid during the call; never deleted here.
    static BOOLEAN parseInt(const String& text, int* outValueRef);
};


#endif
