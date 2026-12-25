#ifndef __APPENDABLE__
#define __APPENDABLE__

#include <stddef.h>
#include "java/lang/String.h"

class Closeable;
class Flushable;
class StringBuilder;

/**
C++ port of `java.lang.Appendable`, with `String` as the only `CharSequence`.
The operations throw `IOException` when they fail.

C++ port note: in Turbo C++ 3.0 a virtual function keeps the return type of
the one it overrides, so the `append` operations, which each class returns as
a reference to itself, are not virtual. The classes implement the
`appendText`, `appendRange` and `appendCharacter` behind them, and may hide
`append` with operations that return their own type.
*/
class Appendable {
  public:
    virtual ~Appendable() {}

    Appendable &
    append(const String &text)
    {
        appendText(text);
        return *this;
    }

    /**
    Appends the characters of `text` from `start` to `end` (not included).
    @throws IndexOutOfBoundsException when they are not in the text
    */
    Appendable &
    append(const String &text, int start, int end)
    {
        appendRange(text, start, end);
        return *this;
    }

    Appendable &
    append(char ch)
    {
        appendCharacter(ch);
        return *this;
    }

    /**
    C++ port note: these replace the dynamic_cast of the cpp version (no RTTI
    on legacy compilers, and `Class` does not describe interfaces).
    @return this object as a `Closeable`, a `Flushable` or a `StringBuilder`,
    or NULL if it is not one
    */
    /// BORROW (return): this object; never deleted by the caller.
    virtual Closeable *asCloseable() { return NULL; }
    /// BORROW (return): this object; never deleted by the caller.
    virtual Flushable *asFlushable() { return NULL; }
    /// BORROW (return): this object; never deleted by the caller.
    virtual StringBuilder *asStringBuilder() { return NULL; }

  protected:
    virtual void
    appendText(const String &text) = 0;

    virtual void
    appendRange(const String &text, int start, int end) = 0;

    virtual void
    appendCharacter(char ch) = 0;
};

#endif
