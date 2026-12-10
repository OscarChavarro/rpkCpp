#ifndef __COLLECTIONS_TXX__
#define __COLLECTIONS_TXX__

#include "java/lang/IllegalArgumentException.h"
#include "java/lang/String.h"
#include "java/util/ArrayList.txx"
#include "java/util/Collections.h"

template <class T> void
Collections<T>::swap(ArrayList<T> &list, long i, long j) {
    T temp = list.get(i);
    list.set(i, list.get(j));
    list.set(j, temp);
}

template <class T> void
Collections<T>::reverse(ArrayList<T> &list) {
    for ( long int i = 0, j = list.size() - 1; i < j; i++, j-- ) {
        T temp = list.get(i);
        list.set(i, list.get(j));
        list.set(j, temp);
    }
}

/**
C++ port note: new gives NULL, without exceptions (Turbo C++ 3.0), when
there is no memory: the list is then shorter than `n` (the callers that
need the whole list check its size).
*/
template <class T> ArrayList<T>
Collections<T>::nCopies(long int n, const T &value) {
    if ( n < 0 ) {
        String msg = String("List length = ") + String::valueOf(n);
        throw IllegalArgumentException(msg);
    }
    // One element, and then the list added to itself (ArrayList::addAll
    // copies a whole array at a time) while it fits; the rest, fewer than
    // the elements already there, are the copies of a shorter list
    ArrayList<T> list;
    list.ensureCapacity(n);
    if ( n == 0 ) {
        return list;
    }
    if ( !list.add(value) ) {
        return list;
    }
    while ( list.size() <= n - list.size() ) {
        if ( !list.addAll(list) ) {
            return list;
        }
    }
    if ( list.size() < n ) {
        ArrayList<T> rest = nCopies(n - list.size(), value);
        list.addAll(rest);
    }
    return list;
}

#endif
