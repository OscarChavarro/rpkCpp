#ifndef __ARRAY_LIST_TXX__
#define __ARRAY_LIST_TXX__

#include "java/lang/IndexOutOfBoundsException.h"
#include "java/lang/String.h"
#include "java/util/ArrayList.h"
#include "java/util/Comparator.h"
#include "java/util/Objects.h"
namespace java {

/**
Result of a Java comparator (`int`, negative when the first argument goes
before the second one) or of a C++ ordering predicate (`bool`, "is less").
*/
inline bool
_goesBefore(int comparison)
{
    return comparison < 0;
}

inline bool
_goesBefore(bool isLess)
{
    return isLess;
}

template <class T>
ArrayList<T>::ArrayList() {
    // As Java's ArrayList: no storage until the first add (an element type
    // may itself hold an ArrayList of its own type), then capacity 10
    currentSize = 0;
    increaseChunk = 10;
    maxSize = 0;
    init();
}

template <class T>
ArrayList<T>::~ArrayList() {
    dispose();
}

template <class T>
void
ArrayList<T>::dispose() {
    if ( Data ) {
        delete[] Data;
        Data = nullptr;
    }
    currentSize = 0;
    maxSize = 0;
}

template <class T>
ArrayList<T>::ArrayList(const ArrayList<T>& other)
    : increaseChunk(other.increaseChunk)
    , currentSize(other.currentSize)
    , maxSize(other.currentSize)
    , Data(nullptr)
{
    if (maxSize > 0) {
        Data = new T[maxSize];
        for (long int i = 0; i < currentSize; i++) {
            Data[i] = other.Data[i];
        }
    }
}

template <class T> ArrayList<T>&
ArrayList<T>::operator=(const ArrayList<T>& other)
{
    if (this == &other) return *this;
    delete[] Data;
    increaseChunk = other.increaseChunk;
    currentSize = other.currentSize;
    maxSize = other.currentSize;
    Data = nullptr;
    if (maxSize > 0) {
        Data = new T[maxSize];
        for (long int i = 0; i < currentSize; i++) {
            Data[i] = other.Data[i];
        }
    }
    return *this;
}

template <class T>
ArrayList<T>::ArrayList(ArrayList<T>&& other) noexcept
    : increaseChunk(other.increaseChunk)
    , currentSize(other.currentSize)
    , maxSize(other.maxSize)
    , Data(other.Data)
{
    other.Data = nullptr;
    other.currentSize = 0;
    other.maxSize = 0;
}

template <class T> ArrayList<T>&
ArrayList<T>::operator=(ArrayList<T>&& other) noexcept
{
    if (this == &other) return *this;
    delete[] Data;
    increaseChunk = other.increaseChunk;
    currentSize = other.currentSize;
    maxSize = other.maxSize;
    Data = other.Data;
    other.Data = nullptr;
    other.currentSize = 0;
    other.maxSize = 0;
    return *this;
}

template <class T> bool
ArrayList<T>::add(T voxelData)
{
    if ( currentSize >= maxSize ) {
        // As java.util.ArrayList, grows by half of its capacity (at least by
        // increaseChunk), so adding n elements takes O(n) time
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
            return false;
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
    return true;
}

template <class T> long int
ArrayList<T>::size() const {
    return currentSize;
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
    // The array and the size in local variables: a store of a char may
    // change any memory, so the fields would be read again for each element
    const T *oldData = Data;
    const long int count = currentSize;
    for (long int i = 0; i < count; i++) {
        newData[i] = oldData[i];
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
        throw IndexOutOfBoundsException(
            String("ArrayList.add: index ") + String::valueOf(pos) +
            " in a list with " + String::valueOf(currentSize) + " elements");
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
    if ( pos < 0 || pos >= currentSize ) {
        throw IndexOutOfBoundsException(
            String("ArrayList.remove: index ") + String::valueOf(pos) +
            " in a list with " + String::valueOf(currentSize) + " elements");
    }
    for ( long i = pos; i < size()-1; i++ ) {
        Data[i] = Data[i+1];
    }
    currentSize--;
}

template <class T>
template <class U>
typename _ArrayListElementRemoval<U>::type
ArrayList<T>::remove(const typename _ArrayListElementRemoval<U>::element &data)
{
    long int i;
    for ( i = 0; i < size(); i++ ) {
        if ( Objects::equals(Data[i], data) ) {
            remove(i);
            return true;
        }
    }
    return false;
}

template <class T> void
ArrayList<T>::set(long int pos, T elem) {
    Data[pos] = elem;
}

template <class T> void
ArrayList<T>::clear() {
    currentSize = 0;
}

template <class T> bool
ArrayList<T>::isEmpty() const {
    return currentSize == 0;
}

template <class T> long int
ArrayList<T>::indexOf(const T &elem) const {
    for ( long int i = 0; i < currentSize; i++ ) {
        if ( Objects::equals(Data[i], elem) ) {
            return i;
        }
    }
    return -1;
}

template <class T> bool
ArrayList<T>::contains(const T &elem) const {
    return indexOf(elem) >= 0;
}

template <class T> bool
ArrayList<T>::addAll(const ArrayList<T> &other) {
    const long int count = other.currentSize;
    if ( count == 0 ) {
        return false;
    }
    const long int needed = currentSize + count;
    if ( needed > maxSize ) {
        // As java.util.ArrayList: to the size needed, and at least by half
        // of the capacity, so that a series of addAll takes O(n) time
        const long int grown = maxSize + maxSize / 2;
        ensureCapacity(needed > grown ? needed : grown);
    }
    // Read after ensureCapacity: when other is this list, its elements are
    // copied after themselves, into the free part of the same array. The
    // arrays in local variables, as in ensureCapacity
    const T *source = other.Data;
    T *target = Data + currentSize;
    for ( long int i = 0; i < count; i++ ) {
        target[i] = source[i];
    }
    currentSize = needed;
    return true;
}

template <class T> bool
ArrayList<T>::equals(const ArrayList<T> &other) const {
    if ( currentSize != other.currentSize ) {
        return false;
    }
    for ( long int i = 0; i < currentSize; i++ ) {
        if ( !Objects::equals(Data[i], other.Data[i]) ) {
            return false;
        }
    }
    return true;
}

template <class T>
template <class C>
void
ArrayList<T>::mergeSort(T *buffer, long int from, long int to, const C &comparator)
{
    if ( to - from < 2 ) {
        return;
    }
    long int middle = from + (to - from) / 2;
    mergeSort(buffer, from, middle, comparator);
    mergeSort(buffer, middle, to, comparator);
    // Only "goes before" questions are asked (as the C++ ordering
    // predicates do), so both kinds of comparators give the same result
    if ( !_goesBefore(_compareWith(comparator, Data[middle], Data[middle - 1])) ) {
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
        if ( _goesBefore(_compareWith(comparator, Data[right], buffer[left])) ) {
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

template <class T>
void
ArrayList<T>::sort(decltype(nullptr)) {
    sort(_NaturalOrderComparator<T>());
}

template <class T>
template <class C>
void
ArrayList<T>::sort(const C &comparator) {
    if ( currentSize < 2 ) {
        return;
    }
    T *buffer = new T[currentSize];
    mergeSort(buffer, 0, currentSize, comparator);
    delete[] buffer;
}

template <class T>
Iterator<T>
ArrayList<T>::iterator() const
{
    class ArrayListIterator : public Iterator<T> {
      public:
        explicit ArrayListIterator(const ArrayList<T> *list)
        {
            this->source = list;
            this->sizeOf = &ArrayListIterator::count;
            this->elementAt = &ArrayListIterator::at;
        }

        static long
        count(const void *list)
        {
            return static_cast<const ArrayList<T> *>(list)->size();
        }

        static const T &
        at(const void *list, long index)
        {
            return static_cast<const ArrayList<T> *>(list)->get(index);
        }
    };
    return ArrayListIterator(this);
}

}

#endif
