#ifndef __ARRAY_LIST_TXX__
#define __ARRAY_LIST_TXX__

#include <stddef.h>
#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/IndexOutOfBoundsException.h"
#include "java/lang/String.h"
#include "java/util/ArrayList.h"

/**
@return a new array of `n` elements, or NULL when `n` is not positive. The
first argument only selects `T` (legacy compilers lack explicit template
arguments for functions).

C++ port note: gcc 2.7.2 with -fhandle-exceptions crashes when a member
function of a class template stores the result of `new T[]` and then
tests it, so `ArrayList::init` allocates through this function.
*/
/// OWN (return): new object; the caller deletes it.
template <class T>
T *
newArrayListStorage(T *, long int n)
{
    if (n > 0) {
        return new T[n];
    }
    return NULL;
}

template <class T>
void
ArrayList<T>::init()
{
    Data = newArrayListStorage((T *)NULL, maxSize);
    if (maxSize > 0 && !Data) {
        maxSize = 0;
    }
    currentSize = 0;
}

template <class T>
void
ArrayList<T>::dispose() {
    if ( Data ) {
        delete[] Data;
        Data = NULL;
    }
    currentSize = 0;
    maxSize = 0;
}

template <class T>
void
ArrayList<T>::copyFrom(const ArrayList<T>& other)
{
    increaseChunk = other.increaseChunk;
    currentSize = other.currentSize;
    maxSize = other.maxSize;
    Data = newArrayListStorage((T *)NULL, maxSize);
    // new without exceptions (Turbo C++): without storage, an empty list
    if (maxSize > 0 && !Data) {
        currentSize = 0;
        maxSize = 0;
        return;
    }
    for (long int i = 0; i < currentSize; i++) {
        Data[i] = other.Data[i];
    }
}

template <class T>
void
ArrayList<T>::assignFrom(const ArrayList<T>& other)
{
    if (this == &other) return;
    delete[] Data;
    copyFrom(other);
}

template <class T> BOOLEAN
ArrayList<T>::add(T voxelData)
{
    if ( currentSize >= maxSize ) {
        // Grows by half of the capacity, as java.util.ArrayList, and at
        // least by the increase chunk: appending is amortized constant time
        long int growth = maxSize / 2;
        if ( growth < increaseChunk ) {
            growth = increaseChunk;
        }
        long int newMaxSize = maxSize + growth;
        if ( newMaxSize <= maxSize ) {
            newMaxSize = maxSize + 1;
        }

        /// OWN: handed to `Data`.
        T *newData = new T[newMaxSize];
        if ( !newData ) {
            return FALSE;
        }

        for ( long int i = 0; i < currentSize; i++ ) {
            newData[i] = Data[i];
        }

        delete[] Data;
        Data = newData;
        maxSize = newMaxSize;
    }
    Data[currentSize] = voxelData;
    currentSize++;
    return TRUE;
}

template <class T> long int
ArrayList<T>::size() const {
    return currentSize;
}

template <class T> BOOLEAN
ArrayList<T>::isEmpty() const {
    return currentSize == 0;
}

template <class T> T &
ArrayList<T>::get(long int i) {
    return Data[i];
}

template <class T> const T &
ArrayList<T>::get(long int i) const {
    return Data[i];
}

template <class T> void
ArrayList<T>::ensureCapacity(long int n) {
    if (n <= maxSize) return;
    /// OWN: handed to `Data`.
    T* newData = new T[n];
    // new without exceptions (Turbo C++): the list is left unchanged
    if (newData == NULL) return;
    // The array and the size in local variables: a store of a char may
    // change any memory, so the fields would be read again for each element
    /// BORROW: `Data`; valid in this function; never deleted here.
    const T *oldDataRef = Data;
    const long int count = currentSize;
    for (long int i = 0; i < count; i++) {
        newData[i] = oldDataRef[i];
    }
    delete[] Data;
    Data = newData;
    maxSize = n;
}

/**
As `java.util.List.add(int, E)`: inserts `elem` at `pos` and shifts the
elements from `pos` on one place to the right. `pos == size()` appends.
@throws IndexOutOfBoundsException when `pos < 0` or `pos > size()`; the
list is left unchanged
*/
template <class T> void
ArrayList<T>::add(long int pos, T elem)
{
    if ( pos < 0 || pos > currentSize ) {
        String msg = String("ArrayList.add: index ") + String::valueOf(pos) +
            " in a list with " + String::valueOf(currentSize) + " elements";
        throw IndexOutOfBoundsException(msg);
    }
    // Grows (when full) with the same policy as add(T), which copies `elem`
    // before any storage is released
    add(elem);
    for ( long int i = currentSize - 1; i > pos; i-- ) {
        Data[i] = Data[i - 1];
    }
    Data[pos] = elem;
}

/**
As `java.util.List.remove(int)`: removes the element at `pos` and shifts the
following ones one place to the left.
@throws IndexOutOfBoundsException when `pos < 0` or `pos >= size()`; the
list is left unchanged
*/
template <class T> void
ArrayList<T>::remove(long int pos)
{
    removeAt(pos);
}

// Not ambiguous with remove(const T &) when T is long
template <class T> void
ArrayList<T>::removeAt(long int pos)
{
    if ( pos < 0 || pos >= currentSize ) {
        String msg = String("ArrayList.remove: index ") + String::valueOf(pos) +
            " in a list with " + String::valueOf(currentSize) + " elements";
        throw IndexOutOfBoundsException(msg);
    }
    for ( long i = pos; i < size()-1; i++ ) {
        Data[i] = Data[i+1];
    }
    currentSize--;
}

template <class T> BOOLEAN
ArrayList<T>::remove(const T &data)
{
    for ( long int i = 0; i < currentSize; i++ ) {
        if ( Objects<T>::equals(Data[i], data) ) {
            removeAt(i);
            return TRUE;
        }
    }
    return FALSE;
}

template <class T> void
ArrayList<T>::set(long int pos, T elem) {
    Data[pos] = elem;
}

template <class T> void
ArrayList<T>::clear() {
    currentSize = 0;
}

template <class T> long int
ArrayList<T>::indexOf(const T &elem) const {
    for ( long int i = 0; i < currentSize; i++ ) {
        if ( Objects<T>::equals(Data[i], elem) ) {
            return i;
        }
    }
    return -1;
}

template <class T> BOOLEAN
ArrayList<T>::contains(const T &elem) const {
    return indexOf(elem) >= 0;
}

/**
Sorts the elements in [from, to), using `bufferRef` as temporary storage.
*/
template <class T> void
ArrayList<T>::mergeSort(T *bufferRef, long int from, long int to,
    const Comparator<T> &comparator)
{
    if ( to - from < 2 ) {
        return;
    }
    long int middle = from + (to - from) / 2;
    mergeSort(bufferRef, from, middle, comparator);
    mergeSort(bufferRef, middle, to, comparator);
    if ( comparator.compare(Data[middle - 1], Data[middle]) <= 0 ) {
        return;
    }
    long int i;
    for ( i = from; i < middle; i++ ) {
        bufferRef[i] = Data[i];
    }
    long int left = from;
    long int right = middle;
    long int target = from;
    while ( left < middle && right < to ) {
        // Takes the right element only when strictly smaller: stable
        if ( comparator.compare(Data[right], bufferRef[left]) < 0 ) {
            Data[target++] = Data[right++];
        }
        else {
            Data[target++] = bufferRef[left++];
        }
    }
    while ( left < middle ) {
        Data[target++] = bufferRef[left++];
    }
}

template <class T> void
ArrayList<T>::sort(const Comparator<T> &comparator) {
    if ( currentSize < 2 ) {
        return;
    }
    /// OWN: workspace of the merges; deleted at the end of this function.
    T *buffer = new T[currentSize];
    try {
        mergeSort(buffer, 0, currentSize, comparator);
    }
#ifndef VSDK_WITHOUT_EXCEPTIONS
    catch ( ... ) {
        // The comparator can throw
        delete[] buffer;
        throw;
    }
#endif
    delete[] buffer;
}

template <class T> BOOLEAN
ArrayList<T>::equals(const ArrayList<T> &other) const {
    if ( currentSize != other.currentSize ) {
        return FALSE;
    }
    for ( long int i = 0; i < currentSize; i++ ) {
        if ( !Objects<T>::equals(Data[i], other.Data[i]) ) {
            return FALSE;
        }
    }
    return TRUE;
}

/**
C++ port note: new gives NULL, without exceptions (Turbo C++ 3.0), when
there is no memory: without room for half of the capacity more, the list
grows to the size needed only, and without that either it is left
unchanged (false).
*/
template <class T> BOOLEAN
ArrayList<T>::addAll(const ArrayList<T> &other) {
    const long int count = other.currentSize;
    if ( count == 0 ) {
        return FALSE;
    }
    const long int needed = currentSize + count;
    if ( needed > maxSize ) {
        // As java.util.ArrayList: to the size needed, and at least by half
        // of the capacity, so that a series of addAll takes O(n) time
        const long int grown = maxSize + maxSize / 2;
        ensureCapacity(needed > grown ? needed : grown);
        if ( needed > maxSize ) {
            ensureCapacity(needed);
        }
        if ( needed > maxSize ) {
            return FALSE;
        }
    }
    // Read after ensureCapacity: when other is this list, its elements are
    // copied after themselves, into the free part of the same array. The
    // arrays in local variables, as in ensureCapacity
    /// BORROW: storage of the other list; valid in this function; never deleted here.
    const T *sourceRef = other.Data;
    /// BORROW: free part of the storage of this list; valid in this function; never deleted here.
    T *targetRef = Data + currentSize;
    for ( long int i = 0; i < count; i++ ) {
        targetRef[i] = sourceRef[i];
    }
    currentSize = needed;
    return TRUE;
}

template <class T> void
ArrayList<T>::addRemaining(Iterator<T> elements) {
    while ( elements.hasNext() ) {
        add(elements.next());
    }
}

template <class T> long
ArrayList<T>::iteratorSize(const void *listRef) {
    return ((const ArrayList<T> *)listRef)->currentSize;
}

template <class T> const T &
ArrayList<T>::iteratorElement(const void *listRef, long index) {
    return ((const ArrayList<T> *)listRef)->Data[index];
}

template <class T> Iterator<T>
ArrayList<T>::iterator() const {
    return _CollectionIterator<T>(this, iteratorSize, iteratorElement);
}

#endif
