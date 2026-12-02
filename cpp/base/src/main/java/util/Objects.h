#ifndef __JAVA_OBJECTS__
#define __JAVA_OBJECTS__

namespace java {

/**
Emulation of `java.util.Objects`.
*/
class Objects {
  private:
    template <class A, class B>
    static auto
    equalsOf(const A &a, const B &b, int) -> decltype(a.equals(b))
    {
        return a.equals(b);
    }

    template <class A, class B>
    static bool
    equalsOf(const A &a, const B &b, long)
    {
        return a == b;
    }

  public:
    /**
    As Java `Objects.equals`: `a.equals(b)` for the types that have
    `equals` (the emulations of Java classes), and `==` for the primitive
    types and pointers (Java references compared by identity).
    */
    template <class A, class B>
    static bool
    equals(const A &a, const B &b)
    {
        return equalsOf(a, b, 0);
    }
};

}

#endif
