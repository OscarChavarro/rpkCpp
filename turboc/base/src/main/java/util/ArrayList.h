#ifndef __ARRAY_LIST__
#define __ARRAY_LIST__

#include <stddef.h>
#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/Object.h"
#include "java/util/Comparator.h"
#include "java/util/Iterator.h"
#include "java/util/Objects.h"

template<class T>
class ArrayList : public Object {
private:
    long int increaseChunk;
    long int currentSize;
    long int maxSize;
    /// OWN: deleted in `ArrayList::add`, `ArrayList::assignFrom`, `ArrayList::dispose`.
    T *Data;

    /// BORROW: `bufferRef`: workspace made and deleted by `sort`; valid during the call; never
    /// deleted here.
    void mergeSort(T *bufferRef, long int from, long int to,
                   const Comparator<T> &comparator);

    void init();
    void copyFrom(const ArrayList& other);
    void addRemaining(Iterator<T> elements);
    void removeAt(long int pos);

    // The functions of `iterator()`
    /// BORROW: `listRef`: valid during the call; never deleted here.
    static long iteratorSize(const void *listRef);
    /// BORROW: `listRef`: valid during the call; never deleted here.
    static const T &iteratorElement(const void *listRef, long index);
    void assignFrom(const ArrayList& other);

public:
    // C++ port note: the constructors, the assignment and the destructor are
    // defined in the class body, calling members defined out of it: gcc
    // 2.7.2 does not instantiate the out of class ones when they are only
    // used by the copy constructors and assignments it synthesizes
    ArrayList()
    {
        // Storage is allocated on the first insertion, as many lists of the
        // port stay empty (saves memory on 16 bit targets)
        currentSize = 0;
        increaseChunk = 100;
        maxSize = 0;
        init();
    }
    explicit ArrayList(long i)
    {
        currentSize = 0;
        increaseChunk = i;
        maxSize = increaseChunk;
        init();
    }

    /**
    As Java `ArrayList(Collection)`: the elements of a collection (the next
    ones of its `iterator()`) in its iteration order.

    C++ port note: legacy compilers have no member templates, so it takes
    the iterator and not the collection, i.e. `keys(set.iterator())`.
    */
    explicit ArrayList(const Iterator<T>& elements)
    {
        currentSize = 0;
        increaseChunk = 100;
        maxSize = 0;
        init();
        addRemaining(elements);
    }
    ArrayList(const ArrayList& other) : Data(NULL)
    {
        copyFrom(other);
    }

    ArrayList& operator=(const ArrayList& other)
    {
        assignFrom(other);
        return *this;
    }

    ~ArrayList()
    {
        dispose();
    }

    void dispose();

    long int size() const;
    BOOLEAN isEmpty() const;

    /**
    As Java `List.get`: the element itself (a reference), so that it can be
    changed in place, as an object of a Java list.
    */
    T &get(long int i);
    const T &get(long int i) const;

    BOOLEAN add(T elem);

    /**
    As Java `ArrayList.ensureCapacity`: room for `minCapacity` elements
    without reallocating.
    */
    void ensureCapacity(long int minCapacity);
    void add(long int pos, T elem);
    void remove(long int pos);

    /**
    As Java `List.remove(Object)`: removes the first element equal
    (`Objects.equals`) to `data`.
    @return true if an element was removed
    Not available for the lists of `long` (and of `long long` in Turbo C++
    3.0, where it is the same type), as the call is ambiguous with
    `remove(long)` (Java tells them apart by boxing).
    */
    BOOLEAN remove(const T &data);
    void set(long int pos, T elem);
    void clear();

    /**
    As Java `ArrayList.iterator`: the elements from index 0 on.
    */
    Iterator<T> iterator() const;

    /**
    @return the index of the first element equal (`Objects.equals`) to
    `elem`, or -1
    */
    long int indexOf(const T &elem) const;
    BOOLEAN contains(const T &elem) const;
    /**
    As Java `ArrayList.addAll(Collection)`: appends the elements of
    `other` in their order; `list.addAll(list)` appends a copy of the list.
    @return true if this list changed
    */
    BOOLEAN addAll(const ArrayList &other);

    /**
    @return true if both lists have equal (`Objects.equals`) elements in
    the same order (Java `List.equals`)
    */
    BOOLEAN equals(const ArrayList &other) const;

    /**
    Emulation of `java.util.List.sort`: stable merge sort (equal elements
    keep their relative order).
    */
    void sort(const Comparator<T> &comparator);
};

#include "java/util/ArrayList.txx"

#endif
