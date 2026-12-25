#ifndef __COMPARATOR__
#define __COMPARATOR__

/**
Natural order of two values (internal to the collections): the C++
`operator<` of the primitive types, while the classes with `compareTo` (the
`java.lang.Comparable` emulations) declare an exact overload that calls it.
*/
template <class A, class B>
inline int _naturalOrderValueLess(const A& a, const B& b)
{
    return a < b;
}

#ifdef __TURBOC__
/* Turbo compares only offsets with the built-in far-pointer operator<.
 * Ordered containers need a total order that also distinguishes selectors,
 * matching the pointer identity used by cpp's std::set/std::map. */
/// BORROW: `aRef`, `bRef`: valid during the call; never deleted here.
template <class T>
inline int _naturalOrderValueLess(T* aRef, T* bRef)
{
    return (unsigned long)aRef < (unsigned long)bRef;
}
#endif

/**
@return true when `a` goes before `b` in the natural order of their type
*/
template <class A, class B>
#ifdef __TURBOC__
/* Materialize values before overloaded dispatch: TCC cannot deduce a
 * pointer through const T&, nor partially order two by-value templates. */
inline int _naturalOrderLess(A a, B b)
#else
inline int _naturalOrderLess(const A& a, const B& b)
#endif
{
    return _naturalOrderValueLess(a, b);
}

/**
Emulation of `java.util.Comparator`: a total order over the elements of a
collection, used by `ArrayList::sort`.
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
Emulation of `java.util.Comparator.naturalOrder()` (internal to the
collections): `compareTo`, or `operator<` for the primitive types.
*/
template <class T>
class _NaturalOrderComparator : public Comparator<T> {
  public:
    virtual int compare(const T &a, const T &b) const
    {
        if ( _naturalOrderLess(a, b) ) {
            return -1;
        }
        if ( _naturalOrderLess(b, a) ) {
            return 1;
        }
        return 0;
    }
};

#endif
