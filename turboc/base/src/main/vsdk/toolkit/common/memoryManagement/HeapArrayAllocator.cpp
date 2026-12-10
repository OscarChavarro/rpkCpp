#include "java/util/ArrayList.txx"
#include "java/util/Collections.h"
#include "vsdk/toolkit/common/memoryManagement/HeapArrayAllocator.h"

// Built before main, so no thread can see it half constructed
HeapArrayAllocator HeapArrayAllocator::instance;

// Each array is a list of copies of zero (Collections.nCopies, which copies
// whole arrays at a time); a negative length gives an empty array.
// C++ port note: new gives NULL, without exceptions (Turbo C++ 3.0), when
// there is no memory: nCopies (or the copy of its list) then gives a shorter
// list, and the array is left empty. The storage of the array is released
// first, as 16 bit targets have little memory.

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
    const long int n = length > 0 ? length : 0;
    outArray.dispose();
    outArray = Collections<double>::nCopies(n, 0.0);
    if ( outArray.size() != n ) {
        // new without exceptions (Turbo C++): no storage, an empty list
        outArray = ArrayList<double>();
    }
}

void
HeapArrayAllocator::allocateFloat32(ArrayList<float> &outArray, long int length)
{
    const long int n = length > 0 ? length : 0;
    outArray.dispose();
    outArray = Collections<float>::nCopies(n, 0.0f);
    if ( outArray.size() != n ) {
        // new without exceptions (Turbo C++): no storage, an empty list
        outArray = ArrayList<float>();
    }
}

void
HeapArrayAllocator::allocateInt32(ArrayList<int> &outArray, long int length)
{
    const long int n = length > 0 ? length : 0;
    outArray.dispose();
    outArray = Collections<int>::nCopies(n, 0);
    if ( outArray.size() != n ) {
        // new without exceptions (Turbo C++): no storage, an empty list
        outArray = ArrayList<int>();
    }
}

void
HeapArrayAllocator::allocateUint8(ArrayList<char> &outArray, long int length)
{
    const long int n = length > 0 ? length : 0;
    outArray.dispose();
    outArray = Collections<char>::nCopies(n, ((char)0));
    if ( outArray.size() != n ) {
        // new without exceptions (Turbo C++): no storage, an empty list
        outArray = ArrayList<char>();
    }
}

void
HeapArrayAllocator::allocateUint32(ArrayList<unsigned int> &outArray, long int length)
{
    const long int n = length > 0 ? length : 0;
    outArray.dispose();
    outArray = Collections<unsigned int>::nCopies(n, 0u);
    if ( outArray.size() != n ) {
        // new without exceptions (Turbo C++): no storage, an empty list
        outArray = ArrayList<unsigned int>();
    }
}

void
HeapArrayAllocator::allocateUint8Buffer(ArrayList<char> &outArray, long int length)
{
    const long int n = length > 0 ? length : 0;
    outArray.dispose();
    outArray = Collections<char>::nCopies(n, ((char)0));
    if ( outArray.size() != n ) {
        // new without exceptions (Turbo C++): no storage, an empty list
        outArray = ArrayList<char>();
    }
}
