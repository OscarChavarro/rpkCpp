#ifndef __ARRAY_ALLOCATOR__
#define __ARRAY_ALLOCATOR__

#include "java/util/ArrayList.h"

/**
Allocator of the bulk arrays of the model: vertex and index arrays of the
meshes, the flat arrays of the acceleration structures and grids, image and
depth buffers, height fields and volumes. Every object holding such arrays
has an allocator (`HeapArrayAllocator` by default, `setArrayAllocator` to
change it) and allocates them through it in its init and build methods; the
structures a mesh builds take the allocator of the mesh.

The heap implementation allocates ordinary arrays. The point of the
interface is the TypeScript port, where a shared implementation places the
arrays in shared memory so that workers read one copy of the scene (main
step 3 of the shared memory plan); the other ports keep the same calls, so
the ports stay 1:1.

The arrays come filled with zeros. C++ port note: Java returns the new
array; here the caller's list becomes it (an output parameter, so no array
is copied), and `allocateUint8Buffer` (a direct buffer in Java) gives the
same list as `allocateUint8`. The objects do not own their allocator.
*/
class ArrayAllocator {
  public:
    virtual ~ArrayAllocator();
    virtual void allocateFloat64(java::ArrayList<double> &outArray, long int length) = 0;
    virtual void allocateFloat32(java::ArrayList<float> &outArray, long int length) = 0;
    virtual void allocateInt32(java::ArrayList<int> &outArray, long int length) = 0;
    virtual void allocateUint8(java::ArrayList<char> &outArray, long int length) = 0;
    virtual void allocateUint32(java::ArrayList<unsigned int> &outArray, long int length) = 0;
    virtual void allocateUint8Buffer(java::ArrayList<char> &outArray, long int length) = 0;
};

#endif
