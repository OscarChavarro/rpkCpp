#ifndef __JAVA_COLLECTIONS_TXX__
#define __JAVA_COLLECTIONS_TXX__

#include "java/lang/IllegalArgumentException.h"
#include "java/lang/String.h"
#include "java/util/ArrayList.txx"
#include "java/util/Collections.h"
namespace java {

template <class T> void
Collections::swap(ArrayList<T> &list, long i, long j) {
    T temp = list.get(i);
    list.set(i, list.get(j));
    list.set(j, temp);
}

template <class T, class C> void
Collections::sort(ArrayList<T> &list, const C &comparator) {
    list.sort(comparator);
}

template <class T> void
Collections::reverse(ArrayList<T> &list) {
    for ( long i = 0, j = list.size() - 1; i < j; i++, j-- ) {
        T temp = list.get(i);
        list.set(i, list.get(j));
        list.set(j, temp);
    }
}

template <class T> ArrayList<T>
Collections::nCopies(long n, const T &value) {
    if ( n < 0 ) {
        throw IllegalArgumentException(String("List length = ") + String::valueOf(n));
    }
    // One element, and then the list added to itself (ArrayList::addAll
    // copies a whole array at a time) while it fits; the rest, fewer than
    // the elements already there, are the copies of a shorter list
    ArrayList<T> list;
    list.ensureCapacity(n);
    if ( n == 0 ) {
        return list;
    }
    list.add(value);
    while ( list.size() <= n - list.size() ) {
        list.addAll(list);
    }
    if ( list.size() < n ) {
        list.addAll(nCopies(n - list.size(), value));
    }
    return list;
}

}

#endif
