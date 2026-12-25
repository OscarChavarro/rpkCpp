#ifndef __FLOAT__
#define __FLOAT__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"

class Float {
  public:
    static const float MIN_VALUE;
    static const float MAX_VALUE;

    static BOOLEAN isFinite(float a);

    /**
    Emulation of `Float.parseFloat`: leading and trailing white space is
    ignored.
    @param text text with a decimal number
    @return the number
    @throws NumberFormatException if the text is not a number
    */
    static float parseFloat(const String& text);

    /**
    `parseFloat` that reports an invalid text instead of throwing.
    C++ port note: returns false instead of throwing, for the code that
    must also run without exceptions (Turbo C++ 3.0)
    @param text text with a decimal number
    @param outValueRef the number, unchanged if the text is not valid
    @return false if the text is not a number
    */
    /// BORROW: `outValueRef`: valid during the call; never deleted here.
    static BOOLEAN parseFloat(const String& text, float* outValueRef);

    /**
    Emulation of `Float.toString`: the shortest decimal text that reads
    back as the same float, written as `Double::toString` does ("0.1",
    "1.0E7").
    @param value number to write
    @return the text of the number
    */
    static String toString(float value);
};


#endif
