#ifndef __TREE_MAP_ENTRY__
#define __TREE_MAP_ENTRY__

/**
An entry of a `TreeMap` (internal to `TreeMap`).
*/
template <class K, class V>
class _TreeMapEntry {
  private:
    K key;
    V value;

  public:
    _TreeMapEntry(const K &inKey, const V &inValue):
        key(inKey),
        value(inValue)
    {
    }

    const K &getKey() const { return key; }
    const V &getValue() const { return value; }
    V &getValue() { return value; }
    void setValue(const V &value) { this->value = value; }
};

#endif
