#ifndef __HASH_MAP_ENTRY__
#define __HASH_MAP_ENTRY__

/**
An entry of a `HashMap` bucket (internal to `HashMap`).
*/
template <class K, class V>
class _HashMapEntry {
  public:
    K key;
    V value;
    _HashMapEntry *next;

    _HashMapEntry(const K &inKey, const V &inValue, _HashMapEntry *inNext):
        key(inKey),
        value(inValue),
        next(inNext)
    {
    }
};


#endif
