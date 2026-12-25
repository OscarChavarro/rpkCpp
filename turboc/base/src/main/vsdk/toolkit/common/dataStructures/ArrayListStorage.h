#ifndef __ARRAY_LIST_STORAGE__
#define __ARRAY_LIST_STORAGE__

#include <stddef.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.h"

/**
Contiguous access to the elements of an `ArrayList`, for the native
interfaces that take a C array (graphics buffers, image rows, system calls).
The elements of an `ArrayList` are stored contiguously, so the address of
the first element is the start of an array of `size()` elements. The
address is valid until the list changes its size or capacity.

C++ port note: legacy compilers (gcc 2.7, Turbo C++ 3.0) have no member
templates, so the class itself is a template on the element type, i.e.
`ArrayListStorage<float>::data(list)`.
*/
template <class T>
class ArrayListStorage {
  public:
    /**
    @return the address of the first element, or NULL if the list is empty
    (also when it has capacity for elements not added yet)
    */
    /// BORROW (return): storage of the list; valid until the list changes its size or capacity;
    /// never deleted by the caller.
    static T *data(ArrayList<T> &list)
    {
        return list.isEmpty() ? (T *)NULL : &list.get(0);
    }

    /// BORROW (return): storage of the list; valid until the list changes its size or capacity;
    /// never deleted by the caller.
    static const T *data(const ArrayList<T> &list)
    {
        return list.isEmpty() ? (const T *)NULL : &list.get(0);
    }

    /**
    Exchanges the contents of two lists (what a Java program does by
    exchanging the two references). C++98 has no move semantics: the
    elements are copied.
    */
    static void swapContents(ArrayList<T> &a, ArrayList<T> &b)
    {
        ArrayList<T> temp(a);
        a = b;
        b = temp;
    }
};

#endif
