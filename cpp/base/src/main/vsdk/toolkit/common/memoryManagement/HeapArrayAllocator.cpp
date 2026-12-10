#include "java/util/ArrayList.txx"
#include "java/util/Collections.h"
#include "vsdk/toolkit/common/memoryManagement/HeapArrayAllocator.h"

// Built before main, so no thread can see it half constructed
HeapArrayAllocator HeapArrayAllocator::instance;

// Each array is a list of copies of zero (Collections.nCopies, which copies
// whole arrays at a time); a negative length gives an empty array

HeapArrayAllocator::HeapArrayAllocator()
{
}

HeapArrayAllocator *
HeapArrayAllocator::getInstance()
{
    return &instance;
}

void
HeapArrayAllocator::allocateFloat64(java::ArrayList<double> &outArray, long int length)
{
    outArray = java::Collections::nCopies(length > 0 ? length : 0, 0.0);
}

void
HeapArrayAllocator::allocateFloat32(java::ArrayList<float> &outArray, long int length)
{
    outArray = java::Collections::nCopies(length > 0 ? length : 0, 0.0f);
}

void
HeapArrayAllocator::allocateInt32(java::ArrayList<int> &outArray, long int length)
{
    outArray = java::Collections::nCopies(length > 0 ? length : 0, 0);
}

void
HeapArrayAllocator::allocateUint8(java::ArrayList<char> &outArray, long int length)
{
    outArray = java::Collections::nCopies(length > 0 ? length : 0, static_cast<char>(0));
}

void
HeapArrayAllocator::allocateUint32(java::ArrayList<unsigned int> &outArray, long int length)
{
    outArray = java::Collections::nCopies(length > 0 ? length : 0, 0u);
}

void
HeapArrayAllocator::allocateUint8Buffer(java::ArrayList<char> &outArray, long int length)
{
    outArray = java::Collections::nCopies(length > 0 ? length : 0, static_cast<char>(0));
}
