#ifndef __OBJECTS__
#define __OBJECTS__

#include <string.h>

#include "vsdk/toolkit/common/VSDK.h"

/**
Equality of two values (internal to `Objects`). Turbo C++ 3.0 compiles every
member of the class templates it uses, also for element types without
operator==, so there the generic version compares the bytes (as == does for
numbers and pointers; its arguments go by value, as it does not deduce
`const T &` from pointers), and the classes with `equals` or operator==
declare an exact overload (taken before the template) that calls it.
VSDK_CHECK_ELEMENT_EQUALITY leaves the generic version undefined, so linking
with a modern compiler names the element types compared with it.
*/
#if defined(__TURBOC__)
template <class T> BOOLEAN
vsdkEquals(T a, T b)
{
    return memcmp(&a, &b, sizeof(T)) == 0;
}
#elif defined(VSDK_CHECK_ELEMENT_EQUALITY)
template <class T> BOOLEAN
vsdkEquals(const T &a, const T &b);
#else
template <class T> BOOLEAN
vsdkEquals(const T &a, const T &b)
{
    return a == b;
}
#endif

inline BOOLEAN
vsdkEquals(const double &a, const double &b)
{
    return a == b;
}

inline BOOLEAN
vsdkEquals(const float &a, const float &b)
{
    return a == b;
}

/**
Emulation of `java.util.Objects`.

C++ port note: legacy compilers (gcc 2.7, Turbo C++ 3.0) have no member
templates, so the class itself is a template on the type of the values.
*/
template <class T>
class Objects {
  public:
    /**
    As Java `Objects.equals`: `a.equals(b)` for the types that declare a
    `vsdkEquals` (the emulations of Java classes), and `==` for the
    primitive types and pointers (Java references compared by identity).
    */
    static BOOLEAN equals(const T &a, const T &b)
    {
        return vsdkEquals(a, b);
    }
};

#endif
