#ifndef __COLLECTIONS__
#define __COLLECTIONS__

#include "java/util/ArrayList.h"
namespace java {

/**
Emulation of `java.util.Collections`: static operations on lists.
*/
class Collections final {
  public:
    /**
    Emulation of `Collections.swap(List, int, int)`: exchanges the elements
    at positions `i` and `j` of the list.
    */
    template <class T>
    static void swap(ArrayList<T> &list, long i, long j);

    /**
    Emulation of `Collections.sort(List, Comparator)`: stable sort, see
    `ArrayList::sort`.
    */
    template <class T, class C>
    static void sort(ArrayList<T> &list, const C &comparator);

    /**
    Emulation of `Collections.reverse(List)`.
    */
    template <class T>
    static void reverse(ArrayList<T> &list);

    /**
    Emulation of `Collections.nCopies(int, T)`. The JDK list is immutable;
    here it is returned by value, so the caller gets its own copy, as
    `new ArrayList<>(Collections.nCopies(n, value))` in Java.
    @throws IllegalArgumentException when `n` is negative, as Java
    */
    template <class T>
    static ArrayList<T> nCopies(long n, const T &value);
};

}

#include "java/util/Collections.txx"

#endif
