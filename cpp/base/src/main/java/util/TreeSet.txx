#ifndef __JAVA_TREE_SET_TXX__
#define __JAVA_TREE_SET_TXX__

#include "java/util/ArrayList.txx"
#include "java/util/TreeSet.h"
#include "java/util/Comparator.h"

namespace java {

template <class T>
TreeSet<T>::TreeSet()
{
}

template <class T>
TreeSet<T>::TreeSet(const TreeSet<T> &other) : Object(), elements(other.elements)
{
}

template <class T>
TreeSet<T>::~TreeSet()
{
}

template <class T>
TreeSet<T> &
TreeSet<T>::operator=(const TreeSet<T> &other)
{
    elements = other.elements;
    return *this;
}

/**
@return the index of the first element that is not less than `element`
*/
template <class T>
long
TreeSet<T>::lowerBound(const T &element) const
{
    long low = 0;
    long high = elements.size();
    while ( low < high ) {
        long middle = low + (high - low) / 2;
        if ( _naturalOrderLess(elements.get(middle), element) ) {
            low = middle + 1;
        }
        else {
            high = middle;
        }
    }
    return low;
}

template <class T>
void
TreeSet<T>::clear()
{
    elements.clear();
}

template <class T>
long
TreeSet<T>::size() const
{
    return elements.size();
}

template <class T>
bool
TreeSet<T>::isEmpty() const
{
    return elements.size() == 0;
}

template <class T>
bool
TreeSet<T>::contains(const T &element) const
{
    long index = lowerBound(element);
    return index < elements.size() && !_naturalOrderLess(element, elements.get(index));
}

template <class T>
bool
TreeSet<T>::add(const T &element)
{
    long index = lowerBound(element);
    if ( index < elements.size() && !_naturalOrderLess(element, elements.get(index)) ) {
        return false;
    }
    if ( index == elements.size() ) {
        elements.add(element);
    }
    else {
        elements.add(index, element);
    }
    return true;
}

template <class T>
bool
TreeSet<T>::remove(const T &element)
{
    long index = lowerBound(element);
    if ( index < elements.size() && !_naturalOrderLess(element, elements.get(index)) ) {
        elements.remove(index);
        return true;
    }
    return false;
}

template <class T>
bool
TreeSet<T>::equals(const TreeSet<T> &other) const
{
    if ( elements.size() != other.elements.size() ) {
        return false;
    }
    for ( long i = 0; i < elements.size(); i++ ) {
        if ( _naturalOrderLess(elements.get(i), other.elements.get(i)) ||
             _naturalOrderLess(other.elements.get(i), elements.get(i)) ) {
            return false;
        }
    }
    return true;
}

template <class T>
Iterator<T>
TreeSet<T>::iterator() const
{
    // The elements in order, through the index of the sorted list
    class TreeSetIterator : public Iterator<T> {
      public:
        explicit TreeSetIterator(const TreeSet<T> *set)
        {
            this->source = set;
            this->sizeOf = &TreeSetIterator::count;
            this->elementAt = &TreeSetIterator::at;
        }

        static long
        count(const void *set)
        {
            return static_cast<const TreeSet<T> *>(set)->elements.size();
        }

        static const T &
        at(const void *set, long index)
        {
            return static_cast<const TreeSet<T> *>(set)->elements.get(index);
        }
    };
    return TreeSetIterator(this);
}

template <class T>
const T &
TreeSet<T>::first() const
{
    if ( elements.isEmpty() ) {
        throw NoSuchElementException();
    }
    return elements.get(0);
}

template <class T>
const T &
TreeSet<T>::last() const
{
    if ( elements.isEmpty() ) {
        throw NoSuchElementException();
    }
    return elements.get(elements.size() - 1);
}

}

#endif
