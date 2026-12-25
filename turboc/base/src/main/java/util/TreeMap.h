#ifndef __TREE_MAP__
#define __TREE_MAP__

#include <stddef.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/Object.h"
#include "java/util/ArrayList.h"
#include "java/util/TreeSet.h"
#include "java/util/_TreeMapEntry.h"

/**
Emulation of `java.util.TreeMap`: the entries are kept sorted by key, using
the natural order of the keys (`compareTo`, or `operator<` for the
primitive types); `keySet()` and `values()` give them in that order. Each
entry is allocated on its own, so the value pointers and references
returned by `get` and `putIfAbsent` stay valid while their key is not
removed.
*/
template <class K, class V>
class TreeMap : public Object {
  private:
    /// OWN: elements deleted in `clear`, called by the destructor, and in `remove`.
    ArrayList<_TreeMapEntry<K, V> *> entries;

    long lowerBound(const K &key) const;
    long indexOf(const K &key) const;
    void copyFrom(const TreeMap &other);

  public:
    // C++ port note: defined in the class body, calling members defined out
    // of it, as gcc 2.7.2 does not instantiate the out of class ones when
    // they are only used by the members it synthesizes
    TreeMap()
    {
    }

    TreeMap(const TreeMap &other) : Object()
    {
        copyFrom(other);
    }

    ~TreeMap()
    {
        clear();
    }

    TreeMap &operator=(const TreeMap &other)
    {
        if ( this != &other ) {
            clear();
            copyFrom(other);
        }
        return *this;
    }

    void clear();
    long size() const;
    BOOLEAN isEmpty() const;

    BOOLEAN containsKey(const K &key) const;

    /**
    @return the value of the key, or NULL when the key is not present
    */
    /// BORROW (return): value inside an entry of this map, or null; valid until its key is removed;
    /// never deleted by the caller.
    V *get(const K &key);
    /// BORROW (return): value inside an entry of this map, or null; valid until its key is removed;
    /// never deleted by the caller.
    const V *get(const K &key) const;
    V getOrDefault(const K &key, const V &defaultValue) const;

    /**
    @return true if the key was not present before
    */
    BOOLEAN put(const K &key, const V &value);

    /**
    Inserts the key with the given value only when it is not present.
    @return the value stored for the key
    */
    V &putIfAbsent(const K &key, const V &value);

    /**
    @return true if the key was present
    */
    BOOLEAN remove(const K &key);

    /**
    As Java `TreeMap.keySet`: the keys in ascending order. Deviation: a copy
    of the keys (Java gives a view of the map).
    */
    TreeSet<K> keySet() const;

    /**
    As Java `TreeMap.values`: the values in the order of their keys.
    Deviation: a copy of the values (Java gives a view of the map).
    */
    ArrayList<V> values() const;
};

#include "java/util/TreeMap.txx"

#endif
