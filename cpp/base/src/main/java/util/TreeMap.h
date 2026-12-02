#ifndef __JAVA_TREE_MAP__
#define __JAVA_TREE_MAP__

#include "java/lang/Object.h"
#include "java/util/ArrayList.h"
#include "java/util/TreeSet.h"
#include "java/util/_TreeMapEntry.h"

namespace java {

/**
Emulation of `java.util.TreeMap`: the entries are kept sorted by key, using
the natural order of the keys (`compareTo`, or `operator<` for the
primitive types); `keySet()` and `values()` give them in that order. Each entry is allocated on its own, so the value pointers and
references returned by `get` and `putIfAbsent` stay valid while their key
is not removed.
*/
template <class K, class V>
class TreeMap : public Object {
  private:
    ArrayList<_TreeMapEntry<K, V> *> entries;

    long lowerBound(const K &key) const;
    long indexOf(const K &key) const;
    void copyFrom(const TreeMap &other);

  public:
    TreeMap();
    TreeMap(const TreeMap &other);
    ~TreeMap();

    TreeMap &operator=(const TreeMap &other);

    void clear();
    long size() const;
    bool isEmpty() const;

    bool containsKey(const K &key) const;

    /**
    @return the value of the key, or nullptr when the key is not present
    */
    V *get(const K &key);
    const V *get(const K &key) const;
    V getOrDefault(const K &key, const V &defaultValue) const;

    /**
    @return true if the key was not present before
    */
    bool put(const K &key, const V &value);

    /**
    Inserts the key with the given value only when it is not present.
    @return the value stored for the key
    */
    V &putIfAbsent(const K &key, const V &value);

    /**
    @return true if the key was present
    */
    bool remove(const K &key);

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

}

#endif
