#ifndef __JAVA_ITERATOR__
#define __JAVA_ITERATOR__

#include "java/lang/UnsupportedOperationException.h"
#include "java/util/NoSuchElementException.h"

namespace java {

/**
Emulation of `java.util.Iterator`: a traversal of a collection, given by
its `iterator()`. As in Java, the collection must not change while it is
traversed.

The traversal is given by the collection through the protected fields (an
index over its elements), so that every collection returns the same type.
*/
template <class E>
class Iterator {
  protected:
    const void *source;
    long cursor;
    long (*sizeOf)(const void *source);
    const E &(*elementAt)(const void *source, long index);

    Iterator() : source(nullptr), cursor(0), sizeOf(nullptr), elementAt(nullptr) {}

  public:
    bool
    hasNext() const
    {
        return source != nullptr && cursor < sizeOf(source);
    }

    /**
    @throws NoSuchElementException when there is no next element
    */
    const E &
    next()
    {
        if ( !hasNext() ) {
            throw NoSuchElementException();
        }
        return elementAt(source, cursor++);
    }

    /**
    As Java's default `Iterator.remove`.
    @throws UnsupportedOperationException always
    */
    void
    remove()
    {
        throw UnsupportedOperationException("remove");
    }
};

}

#endif
