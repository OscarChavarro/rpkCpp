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
    static HeapArrayAllocator *getInstance();

    void allocateFloat64(java::ArrayList<double> &outArray, long int length);
    void allocateFloat32(java::ArrayList<float> &outArray, long int length);
    void allocateInt32(java::ArrayList<int> &outArray, long int length);
    void allocateUint8(java::ArrayList<char> &outArray, long int length);
    void allocateUint32(java::ArrayList<unsigned int> &outArray, long int length);
    void allocateUint8Buffer(java::ArrayList<char> &outArray, long int length);
};

#endif
