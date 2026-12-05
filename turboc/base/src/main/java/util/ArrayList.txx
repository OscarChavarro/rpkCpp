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
    Data = NULL;
    if (maxSize > 0) {
        Data = new T[maxSize];
        for (long int i = 0; i < currentSize; i++) {
            Data[i] = other.Data[i];
        }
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
    T* newData = new T[n];
    // new without exceptions (Turbo C++): the list is left unchanged
    if (newData == NULL) return;
    for (long int i = 0; i < currentSize; i++) {
        newData[i] = Data[i];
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
Sorts the elements in [from, to), using `buffer` as temporary storage.
*/
template <class T> void
ArrayList<T>::mergeSort(T *buffer, long int from, long int to,
    const Comparator<T> &comparator)
{
    if ( to - from < 2 ) {
        return;
    }
    long int middle = from + (to - from) / 2;
    mergeSort(buffer, from, middle, comparator);
    mergeSort(buffer, middle, to, comparator);
    if ( comparator.compare(Data[middle - 1], Data[middle]) <= 0 ) {
        return;
    }
    long int i;
    for ( i = from; i < middle; i++ ) {
        buffer[i] = Data[i];
    }
    long int left = from;
    long int right = middle;
    long int target = from;
    while ( left < middle && right < to ) {
        // Takes the right element only when strictly smaller: stable
        if ( comparator.compare(Data[right], buffer[left]) < 0 ) {
            Data[target++] = Data[right++];
        }
        else {
            Data[target++] = buffer[left++];
        }
    }
    while ( left < middle ) {
        Data[target++] = buffer[left++];
    }
}

template <class T> void
ArrayList<T>::sort(const Comparator<T> &comparator) {
    if ( currentSize < 2 ) {
        return;
    }
    T *buffer = new T[currentSize];
    mergeSort(buffer, 0, currentSize, comparator);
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

template <class T> BOOLEAN
ArrayList<T>::addAll(const ArrayList<T> &other) {
    if ( this == &other ) {
        ArrayList<T> copy(other);
        return addAll(copy);
    }
    ensureCapacity(currentSize + other.currentSize);
    for ( long int i = 0; i < other.currentSize; i++ ) {
        add(other.Data[i]);
    }
    return other.currentSize > 0;
}

template <class T> void
ArrayList<T>::addRemaining(Iterator<T> elements) {
    while ( elements.hasNext() ) {
        add(elements.next());
    }
}

template <class T> long
ArrayList<T>::iteratorSize(const void *list) {
    return ((const ArrayList<T> *)list)->currentSize;
}

template <class T> const T &
ArrayList<T>::iteratorElement(const void *list, long index) {
    return ((const ArrayList<T> *)list)->Data[index];
}

template <class T> Iterator<T>
ArrayList<T>::iterator() const {
    return _CollectionIterator<T>(this, iteratorSize, iteratorElement);
}

#endif
