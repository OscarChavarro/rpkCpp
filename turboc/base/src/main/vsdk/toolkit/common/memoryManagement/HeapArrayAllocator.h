#ifndef __HEAP_ARRAY_ALLOCATOR__
#define __HEAP_ARRAY_ALLOCATOR__

#include "vsdk/toolkit/common/memoryManagement/ArrayAllocator.h"

/**
`ArrayAllocator` over the ordinary heap: each call gives the list the
requested number of zeros. Stateless, so one instance serves every object
and thread.
*/
class HeapArrayAllocator : public ArrayAllocator {
  private:
    static HeapArrayAllocator instance;
    HeapArrayAllocator();

  public:
    /** The instance shared by every object (it has no state) */
    /// BORROW (return): static object of the class; valid during the whole program; never deleted
    /// by the caller.
    static HeapArrayAllocator *getInstance();

    void allocateFloat64(ArrayList<double> &outArray, long int length);
    void allocateFloat32(ArrayList<float> &outArray, long int length);
    void allocateInt32(ArrayList<int> &outArray, long int length);
    void allocateUint8(ArrayList<char> &outArray, long int length);
    void allocateUint32(ArrayList<unsigned int> &outArray, long int length);
    void allocateUint8Buffer(ArrayList<char> &outArray, long int length);
};

#endif
