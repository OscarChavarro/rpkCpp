#ifndef __COLLECTIONS__
#define __COLLECTIONS__

#include "java/util/ArrayList.h"

/**
Emulation of `java.util.Collections`: static operations on lists.

C++ port note: legacy compilers (gcc 2.7, Turbo C++ 3.0) have no member
templates, so the class itself is a template on the element type, i.e.
`Collections<int>::reverse(list)`. Sorting is done by `ArrayList::sort`
(as `java.util.List.sort`).
*/
template <class T>
class Collections {
  public:
    /**
    Emulation of `Collections.swap(List, int, int)`: exchanges the elements
    at positions `i` and `j` of the list.
    */
    static void swap(ArrayList<T> &list, long i, long j);

    /**
    Emulation of `Collections.reverse(List)`.
    */
    static void reverse(ArrayList<T> &list);

    /**
    Emulation of `Collections.nCopies(int, T)`. The JDK list is immutable;
    here it is returned by value, so the caller gets its own copy, as
    `new ArrayList<>(Collections.nCopies(n, value))` in Java.
    @throws IllegalArgumentException when `n` is negative, as Java
    */
    static ArrayList<T> nCopies(long int n, const T &value);
};


#include "java/util/Collections.txx"

#endif
