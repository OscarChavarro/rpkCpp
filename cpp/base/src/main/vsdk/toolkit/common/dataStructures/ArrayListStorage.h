#ifndef __ARRAY_LIST_STORAGE__
#define __ARRAY_LIST_STORAGE__

#include "java/util/ArrayList.h"
#include "java/util/ArrayList.txx"

/**
Contiguous access to the elements of a `java::ArrayList`, for the native
interfaces that take a C array (graphics buffers, image rows, system calls).
The elements of an `ArrayList` are stored contiguously, so the address of
the first element is the start of an array of `size()` elements. The
address is valid until the list changes its size or capacity.
*/
class ArrayListStorage {
  public:
    /**
    @return the address of the first element, or nullptr if the list is empty
    */
    template <class T>
    static T *
    data(java::ArrayList<T> &list)
    {
        return list.isEmpty() ? nullptr : &list.get(0);
    }

    template <class T>
    static const T *
    data(const java::ArrayList<T> &list)
    {
        return list.isEmpty() ? nullptr : &list.get(0);
    }

    /**
    Exchanges the contents of two lists without copying their elements
    (what a Java program does by exchanging the two references).
    */
    template <class T>
    static void
    swapContents(java::ArrayList<T> &a, java::ArrayList<T> &b)
    {
        java::ArrayList<T> temp(static_cast<java::ArrayList<T> &&>(a));
        a = static_cast<java::ArrayList<T> &&>(b);
        b = static_cast<java::ArrayList<T> &&>(temp);
    }
};

#endif
