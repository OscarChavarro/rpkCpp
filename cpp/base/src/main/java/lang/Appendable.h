#ifndef __JAVA_APPENDABLE__
#define __JAVA_APPENDABLE__

#include "java/lang/String.h"

namespace java {

/**
C++ port of `java.lang.Appendable`, with `String` as the only `CharSequence`.
The operations throw `IOException` when they fail.
*/
class Appendable {
  public:
    virtual ~Appendable() {}

    virtual Appendable &
    append(const String &text) = 0;

    /**
    Appends the characters of `text` from `start` to `end` (not included).
    @throws IndexOutOfBoundsException when they are not in the text
    */
    virtual Appendable &
    append(const String &text, int start, int end) = 0;

    virtual Appendable &
    append(char ch) = 0;
};

}

#endif
