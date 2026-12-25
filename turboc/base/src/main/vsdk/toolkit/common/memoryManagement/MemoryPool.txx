#ifndef __MEMORY_POOL_TXX__
#define __MEMORY_POOL_TXX__
#include <stddef.h>
#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/common/memoryManagement/MemoryPool.h"
template <class T>
MemoryPool<T>::MemoryPool():
    head(NULL),
    tailRef(NULL),
    currentRef(NULL),
    initialized(FALSE)
{
}

template <class T>
MemoryPool<T>::~MemoryPool() {
    /// OWN: block of the list `head`; deleted in this loop.
    Block *it = head;
    while ( it != NULL ) {
        /// OWN: next block of the list `head`; deleted in the next turn of the loop.
        Block *next = it->getNext();
        destroyBlock(it);
        it = next;
    }
    head = NULL;
    tailRef = NULL;
    currentRef = NULL;
    initialized = FALSE;
}

template <class T>
MemoryPoolBlock *
MemoryPool<T>::createBlock(long int capacityElements) {
    if ( capacityElements <= 0 ) {
        return NULL;
    }
    /// OWN: deleted in this function, returned to the caller.
    Block *block = new Block();
    if ( block == NULL ) {
        return NULL;
    }
    block->setBuffer(new char[capacityElements * ((long int)(sizeof(T)))]);
    if ( block->getBuffer() == NULL ) {
        delete block;
        return NULL;
    }
    block->setCapacityElements(capacityElements);
    return block;
}

template <class T>
void
MemoryPool<T>::destroyBlock(Block *block) {
    if ( block == NULL ) {
        return;
    }
    delete[] block->getBuffer();
    block->setBuffer(NULL);
    delete block;
}

template <class T>
void
MemoryPool<T>::init(long int sizeInBytes) {
    if ( initialized ) {
        return;
    }

    if ( sizeInBytes <= 0 ) {
        return;
    }

    long int elements = sizeInBytes / ((long int)(sizeof(T)));
    if ( elements <= 0 ) {
        elements = 1;
    }

    /// OWN: handed to `head`, handed to `tailRef`, handed to `currentRef`.
    Block *first = createBlock(elements);
    if ( first == NULL ) {
        return;
    }

    head = first;
    tailRef = first;
    currentRef = first;
    initialized = TRUE;
}

template <class T>
T *
MemoryPool<T>::allocate(int numberOfElements) {
    if ( !initialized || numberOfElements <= 0 ) {
        return NULL;
    }

    const long int request = ((long int)(numberOfElements));
    if ( request <= 0 ) {
        return NULL;
    }

    /// ARENA: block of the list `head` of this pool; valid in this function.
    Block *scanRef = currentRef != NULL ? currentRef : tailRef;
    while ( scanRef != NULL ) {
        if ( scanRef->getUsedElements() + request <= scanRef->getCapacityElements() ) {
            /// ARENA: memory of a block of this pool; deleted with the pool.
            T *outRef = ((T *)(
                scanRef->getBuffer() + (scanRef->getUsedElements() * ((long int)(sizeof(T))))));
            scanRef->setUsedElements(scanRef->getUsedElements() + request);
            currentRef = scanRef;
            return outRef;
        }
        scanRef = scanRef->getNext();
    }

    return NULL;
}

template <class T>
void
MemoryPool<T>::free(int numberOfElements) {
    if ( !initialized || numberOfElements <= 0 ) {
        return;
    }

    const long int release = ((long int)(numberOfElements));
    long int remaining = release;
    /// ARENA: block of the list `head` of this pool; valid in this function.
    Block *scanRef = currentRef != NULL ? currentRef : tailRef;
    while ( scanRef != NULL && remaining > 0 ) {
        if ( scanRef->getUsedElements() >= remaining ) {
            scanRef->setUsedElements(scanRef->getUsedElements() - remaining);
            remaining = 0;
            currentRef = scanRef;
        } else {
            remaining -= scanRef->getUsedElements();
            scanRef->setUsedElements(0);
            scanRef = scanRef->getPrev();
            currentRef = scanRef;
        }
    }

    if ( currentRef == NULL ) {
        currentRef = head;
    }
}

template <class T>
void
MemoryPool<T>::clear() {
    /// ARENA: block of the list `head` of this pool; valid in this function.
    for ( Block *itRef = head; itRef != NULL; itRef = itRef->getNext() ) {
        itRef->setUsedElements(0);
    }
    currentRef = head;
}

template <class T>
BOOLEAN
MemoryPool<T>::expand(int numberOfElements) {
    if ( numberOfElements <= 0 ) {
        return TRUE;
    }

    const long int grow = ((long int)(numberOfElements));
    if ( grow <= 0 ) {
        return FALSE;
    }

    /// OWN: handed to `nextRef`, handed to `head`, handed to `tailRef`.
    Block *newBlock = createBlock(grow);
    if ( newBlock == NULL ) {
        return FALSE;
    }

    if ( head == NULL ) {
        head = newBlock;
        tailRef = newBlock;
        currentRef = newBlock;
    } else {
        newBlock->setPrev(tailRef);
        tailRef->setNext(newBlock);
        tailRef = newBlock;
        currentRef = newBlock;
    }
    initialized = TRUE;
    return TRUE;
}

#endif
