#ifndef __ITERATOR__
#define __ITERATOR__

#include <stddef.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/UnsupportedOperationException.h"
#include "java/util/NoSuchElementException.h"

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

    Iterator() : source(NULL), cursor(0), sizeOf(NULL), elementAt(NULL) {}

  public:
    BOOLEAN hasNext() const
    {
        return source != NULL && cursor < (*sizeOf)(source);
    }

    /**
    @throws NoSuchElementException when there is no next element
    */
    const E &next()
    {
        if ( !hasNext() ) {
            throw NoSuchElementException();
        }
        return (*elementAt)(source, cursor++);
    }

    /**
    As Java's default `Iterator.remove`.
    @throws UnsupportedOperationException always
    */
    void remove()
    {
        throw UnsupportedOperationException("remove");
    }
};

/**
The traversal of a collection (internal to the collections), from the
functions that give its size and its elements.

C++ port note: legacy compilers do not take a class local to a member of a
class template, so the collections share this one.
*/
template <class E>
class _CollectionIterator : public Iterator<E> {
  public:
    _CollectionIterator(const void *collection,
                        long (*inSizeOf)(const void *source),
                        const E &(*inElementAt)(const void *source, long index))
    {
        this->source = collection;
        this->sizeOf = inSizeOf;
        this->elementAt = inElementAt;
    }
};

#endif
