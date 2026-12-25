#ifndef __HASH_MAP_ENTRY__
#define __HASH_MAP_ENTRY__

/**
An entry of a `HashMap` bucket (internal to `HashMap`).
*/
template <class K, class V>
class _HashMapEntry {
  private:
    K key;
    V value;
    /// ARENA: next entry of the same bucket of the `HashMap`; deleted in `HashMap::clear` or
    /// `HashMap::remove`.
    _HashMapEntry *nextRef;

  public:
    /// ARENA: `inNextRef`: entry of the same bucket of the `HashMap`, or null; deleted in
    /// `HashMap::clear` or `HashMap::remove`.
    _HashMapEntry(const K &inKey, const V &inValue, _HashMapEntry *inNextRef):
        key(inKey),
        value(inValue),
        nextRef(inNextRef)
    {
    }

    const K &getKey() const { return key; }
    const V &getValue() const { return value; }
    V &getValue() { return value; }
    void setValue(const V &value) { this->value = value; }
    /// ARENA (return): entry of the same bucket of the `HashMap`, or null; deleted in
    /// `HashMap::clear` or `HashMap::remove`.
    _HashMapEntry *getNext() const { return nextRef; }
    /// ARENA: `valueRef`: entry of the same bucket of the `HashMap`, or null; deleted in
    /// `HashMap::clear` or `HashMap::remove`.
    void setNext(_HashMapEntry *valueRef) { nextRef = valueRef; }
};


#endif
