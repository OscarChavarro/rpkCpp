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
    /// BORROW: collection that gave this iterator; must outlive it and not change meanwhile; never
    /// deleted here.
    const void *sourceRef;
    long cursor;
    long (*sizeOf)(const void *sourceRef);
    const E &(*elementAt)(const void *sourceRef, long index);

    Iterator() : sourceRef(NULL), cursor(0), sizeOf(NULL), elementAt(NULL) {}

  public:
    BOOLEAN hasNext() const
    {
        return sourceRef != NULL && cursor < (*sizeOf)(sourceRef);
    }

    /**
    @throws NoSuchElementException when there is no next element
    */
    const E &next()
    {
        if ( !hasNext() ) {
            throw NoSuchElementException();
        }
        return (*elementAt)(sourceRef, cursor++);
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
    /// BORROW: `collectionRef`: valid during the call; never deleted here.
    _CollectionIterator(const void *collectionRef,
                        long (*inSizeOf)(const void *sourceRef),
                        const E &(*inElementAt)(const void *sourceRef, long index))
    {
        this->sourceRef = collectionRef;
        this->sizeOf = inSizeOf;
        this->elementAt = inElementAt;
    }
};

#endif
