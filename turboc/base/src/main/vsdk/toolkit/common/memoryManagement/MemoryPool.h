#ifndef __MEMORY_POOL__
#define __MEMORY_POOL__

#include <stddef.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/Object.h"

/**
Storage block of a `MemoryPool` (not nested in it, so it can be named
without `typename`, unknown to legacy compilers).
*/
class MemoryPoolBlock {
  private:
    /// OWN: deleted in `MemoryPool::destroyBlock`.
    char *buffer;
    long int capacityElements;
    long int usedElements;
    /// ARENA: block of the list `head` of the same `MemoryPool`; deleted with the pool.
    MemoryPoolBlock *prevRef;
    /// ARENA: block of the list `head` of the same `MemoryPool`; deleted with the pool.
    MemoryPoolBlock *nextRef;

  public:
    MemoryPoolBlock(): buffer(NULL), capacityElements(0), usedElements(0), prevRef(NULL), nextRef(NULL) {}

    /// BORROW (return): attribute `buffer`; never deleted by the caller, except by
    /// `MemoryPool::destroyBlock`.
    char *getBuffer() const { return buffer; }
    /// OWN: `value`: kept in attribute `buffer`; deleted in `MemoryPool::destroyBlock`.
    void setBuffer(char *value) { buffer = value; }
    long int getCapacityElements() const { return capacityElements; }
    void setCapacityElements(long int value) { capacityElements = value; }
    long int getUsedElements() const { return usedElements; }
    void setUsedElements(long int value) { usedElements = value; }
    /// ARENA (return): attribute `prevRef`; deleted with the pool.
    MemoryPoolBlock *getPrev() const { return prevRef; }
    /// ARENA: `valueRef`: block of the same pool, or null; deleted with the pool.
    void setPrev(MemoryPoolBlock *valueRef) { prevRef = valueRef; }
    /// ARENA (return): attribute `nextRef`; deleted with the pool.
    MemoryPoolBlock *getNext() const { return nextRef; }
    /// ARENA: `valueRef`: block of the same pool, or null; deleted with the pool.
    void setNext(MemoryPoolBlock *valueRef) { nextRef = valueRef; }
};

template <class T>
class MemoryPool : public Object {
  private:
    typedef MemoryPoolBlock Block;

    /// OWN: first block; all the blocks deleted in the destructor with `destroyBlock`.
    Block *head;
    /// ARENA: last block of the list `head` of this pool; deleted with the pool.
    Block *tailRef;
    /// ARENA: block in use of the list `head` of this pool; deleted with the pool.
    Block *currentRef;
    BOOLEAN initialized;

    /// OWN (return): new block, or null; the caller links it to the list `head`; deleted with
    /// `destroyBlock`.
    static Block *createBlock(long int capacityElements);
    /// OWN: `block`: deleted by the callee.
    static void destroyBlock(Block *block);

  public:
    MemoryPool();
    ~MemoryPool();

    void init(long int sizeInBytes);
    /// ARENA (return): memory of a block of this pool, or null; valid until `free`, `clear` or the
    /// end of the pool; never deleted.
    T *allocate(int numberOfElements);
    void free(int numberOfElements);
    void clear();
    BOOLEAN expand(int numberOfElements);
private:
    // Not copyable: declared and not defined
    MemoryPool(const MemoryPool&);
    MemoryPool& operator=(const MemoryPool&);
};


#endif
