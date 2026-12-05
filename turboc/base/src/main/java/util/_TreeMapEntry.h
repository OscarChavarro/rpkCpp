#ifndef __TREE_MAP_ENTRY__
#define __TREE_MAP_ENTRY__

/**
An entry of a `TreeMap` (internal to `TreeMap`).
*/
template <class K, class V>
class _TreeMapEntry {
  public:
    K key;
    V value;

    _TreeMapEntry(const K &inKey, const V &inValue):
        key(inKey),
        value(inValue)
    {
    }
};

#endif
