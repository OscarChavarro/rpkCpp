#ifndef __COLLECTIONS_TXX__
#define __COLLECTIONS_TXX__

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

template <class T> ArrayList<T>
Collections<T>::nCopies(long int n, const T &value) {
    ArrayList<T> list;
    list.ensureCapacity(n);
    for ( long int i = 0; i < n; i++ ) {
        list.add(value);
    }
    return list;
}

#endif
