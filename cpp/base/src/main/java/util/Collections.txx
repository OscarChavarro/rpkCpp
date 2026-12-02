#ifndef __JAVA_COLLECTIONS_TXX__
#define __JAVA_COLLECTIONS_TXX__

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
    ArrayList<T> list;
    list.ensureCapacity(n);
    for ( long i = 0; i < n; i++ ) {
        list.add(value);
    }
    return list;
}

}

#endif
