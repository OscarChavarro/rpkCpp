#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/memoryManagement/HeapArrayAllocator.h"

// Built before main, so no thread can see it half constructed
HeapArrayAllocator HeapArrayAllocator::instance;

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
    outArray.clear();
    outArray.ensureCapacity(length);
    for ( long int i = 0; i < length; i++ ) {
        outArray.add(0.0);
    }
}

void
HeapArrayAllocator::allocateFloat32(java::ArrayList<float> &outArray, long int length)
{
    outArray.clear();
    outArray.ensureCapacity(length);
    for ( long int i = 0; i < length; i++ ) {
        outArray.add(0.0f);
    }
}

void
HeapArrayAllocator::allocateInt32(java::ArrayList<int> &outArray, long int length)
{
    outArray.clear();
    outArray.ensureCapacity(length);
    for ( long int i = 0; i < length; i++ ) {
        outArray.add(0);
    }
}

void
HeapArrayAllocator::allocateUint8(java::ArrayList<char> &outArray, long int length)
{
    outArray.clear();
    outArray.ensureCapacity(length);
    for ( long int i = 0; i < length; i++ ) {
        outArray.add(0);
    }
}

void
HeapArrayAllocator::allocateUint32(java::ArrayList<unsigned int> &outArray, long int length)
{
    outArray.clear();
    outArray.ensureCapacity(length);
    for ( long int i = 0; i < length; i++ ) {
        outArray.add(0u);
    }
}

void
HeapArrayAllocator::allocateUint8Buffer(java::ArrayList<char> &outArray, long int length)
{
    outArray.clear();
    outArray.ensureCapacity(length);
    for ( long int i = 0; i < length; i++ ) {
        outArray.add(0);
    }
}
