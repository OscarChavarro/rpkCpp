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
HeapArrayAllocator::allocateFloat64(ArrayList<double> &outArray, long int length)
{
    outArray.clear();
    outArray.reserve(length);
    if ( length > 0 && outArray.data() == NULL ) {
        // new without exceptions (Turbo C++): no storage, an empty list
        outArray = ArrayList<double>();
        return;
    }
    for ( long int i = 0; i < length; i++ ) {
        outArray.add(0.0);
    }
}

void
HeapArrayAllocator::allocateFloat32(ArrayList<float> &outArray, long int length)
{
    outArray.clear();
    outArray.reserve(length);
    if ( length > 0 && outArray.data() == NULL ) {
        // new without exceptions (Turbo C++): no storage, an empty list
        outArray = ArrayList<float>();
        return;
    }
    for ( long int i = 0; i < length; i++ ) {
        outArray.add(0.0f);
    }
}

void
HeapArrayAllocator::allocateInt32(ArrayList<int> &outArray, long int length)
{
    outArray.clear();
    outArray.reserve(length);
    if ( length > 0 && outArray.data() == NULL ) {
        // new without exceptions (Turbo C++): no storage, an empty list
        outArray = ArrayList<int>();
        return;
    }
    for ( long int i = 0; i < length; i++ ) {
        outArray.add(0);
    }
}

void
HeapArrayAllocator::allocateUint8(ArrayList<char> &outArray, long int length)
{
    outArray.clear();
    outArray.reserve(length);
    if ( length > 0 && outArray.data() == NULL ) {
        // new without exceptions (Turbo C++): no storage, an empty list
        outArray = ArrayList<char>();
        return;
    }
    for ( long int i = 0; i < length; i++ ) {
        outArray.add(0);
    }
}

void
HeapArrayAllocator::allocateUint32(ArrayList<unsigned int> &outArray, long int length)
{
    outArray.clear();
    outArray.reserve(length);
    if ( length > 0 && outArray.data() == NULL ) {
        // new without exceptions (Turbo C++): no storage, an empty list
        outArray = ArrayList<unsigned int>();
        return;
    }
    for ( long int i = 0; i < length; i++ ) {
        outArray.add(0u);
    }
}

void
HeapArrayAllocator::allocateUint8Buffer(ArrayList<char> &outArray, long int length)
{
    outArray.clear();
    outArray.reserve(length);
    if ( length > 0 && outArray.data() == NULL ) {
        // new without exceptions (Turbo C++): no storage, an empty list
        outArray = ArrayList<char>();
        return;
    }
    for ( long int i = 0; i < length; i++ ) {
        outArray.add(0);
    }
}
