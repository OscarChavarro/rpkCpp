#ifndef __JAVA_COMPARATOR__
#define __JAVA_COMPARATOR__

namespace java {

/**
Natural order of two values (internal to the collections): `compareTo` for
the types that have it (the `java.lang.Comparable` emulations), the C++
`operator<` for the primitive types.
@return a negative number, zero or a positive number
*/
template <class A, class B>
inline auto
_naturalOrderCompare(const A &a, const B &b, int) -> decltype(a.compareTo(b))
{
    return a.compareTo(b);
}

template <class A, class B>
inline int
_naturalOrderCompare(const A &a, const B &b, long)
{
    return a < b ? -1 : (b < a ? 1 : 0);
}

/**
@return true when `a` goes before `b` in the natural order of their type
*/
template <class A, class B>
inline bool
_naturalOrderLess(const A &a, const B &b)
{
    return _naturalOrderCompare(a, b, 0) < 0;
}

/**
Emulation of `java.util.Comparator`: a total order over the elements of a
collection, used by `ArrayList::sort`. Lambdas returning an `int` with the
same convention can be given wherever a comparator is expected.
*/
template <class T>
class Comparator {
  public:
    virtual ~Comparator() {}

    /**
    @return a negative number, zero or a positive number when `a` goes
    before, is equivalent to or goes after `b`
    */
    virtual int compare(const T &a, const T &b) const = 0;
};

/**
The order given to a sort (internal to the collections): a `Comparator`
(its `compare`) or a lambda / C++ ordering predicate (called).
*/
template <class T>
inline int
_compareWith(const Comparator<T> &comparator, const T &a, const T &b)
{
    return comparator.compare(a, b);
}

template <class C, class T>
inline auto
_compareWith(const C &comparator, const T &a, const T &b) -> decltype(comparator(a, b))
{
    return comparator(a, b);
}

/**
Emulation of `java.util.Comparator.naturalOrder()` (internal to the
collections, used by `sort(null)`).
*/
template <class T>
class _NaturalOrderComparator : public Comparator<T> {
  public:
    int
    compare(const T &a, const T &b) const override
    {
        return _naturalOrderCompare(a, b, 0) < 0 ? -1 : (_naturalOrderCompare(b, a, 0) < 0 ? 1 : 0);
    }
};

}

#endif
