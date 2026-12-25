#ifndef __TREE_MAP_TXX__
#define __TREE_MAP_TXX__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.txx"
#include "java/util/TreeMap.h"
#include "java/util/TreeSet.txx"
#include "java/util/Comparator.h"

template <class K, class V>
void
TreeMap<K, V>::copyFrom(const TreeMap<K, V> &other)
{
    entries.ensureCapacity(other.entries.size());
    for ( long i = 0; i < other.entries.size(); i++ ) {
        entries.add(new _TreeMapEntry<K, V>(other.entries.get(i)->getKey(),
            other.entries.get(i)->getValue()));
    }
}

/**
@return the index of the first entry whose key is not less than `key`
*/
template <class K, class V>
long
TreeMap<K, V>::lowerBound(const K &key) const
{
    long low = 0;
    long high = entries.size();
    while ( low < high ) {
        long middle = low + (high - low) / 2;
        if ( _naturalOrderLess(entries.get(middle)->getKey(), key) ) {
            low = middle + 1;
        }
        else {
            high = middle;
        }
    }
    return low;
}

/**
@return the index of the entry with the key, or -1
*/
template <class K, class V>
long
TreeMap<K, V>::indexOf(const K &key) const
{
    long index = lowerBound(key);
    if ( index < entries.size() && !_naturalOrderLess(key, entries.get(index)->getKey()) ) {
        return index;
    }
    return -1;
}

template <class K, class V>
void
TreeMap<K, V>::clear()
{
    for ( long i = 0; i < entries.size(); i++ ) {
        delete entries.get(i);
    }
    entries.clear();
}

template <class K, class V>
long
TreeMap<K, V>::size() const
{
    return entries.size();
}

template <class K, class V>
BOOLEAN
TreeMap<K, V>::isEmpty() const
{
    return entries.size() == 0;
}

template <class K, class V>
BOOLEAN
TreeMap<K, V>::containsKey(const K &key) const
{
    return indexOf(key) >= 0;
}

template <class K, class V>
V *
TreeMap<K, V>::get(const K &key)
{
    long index = indexOf(key);
    if ( index < 0 ) {
        return NULL;
    }
    return &entries.get(index)->getValue();
}

template <class K, class V>
const V *
TreeMap<K, V>::get(const K &key) const
{
    long index = indexOf(key);
    if ( index < 0 ) {
        return NULL;
    }
    return &entries.get(index)->getValue();
}

template <class K, class V>
V
TreeMap<K, V>::getOrDefault(const K &key, const V &defaultValue) const
{
    long index = indexOf(key);
    if ( index < 0 ) {
        return defaultValue;
    }
    return entries.get(index)->getValue();
}

template <class K, class V>
BOOLEAN
TreeMap<K, V>::put(const K &key, const V &value)
{
    long index = lowerBound(key);
    if ( index < entries.size() && !_naturalOrderLess(key, entries.get(index)->getKey()) ) {
        entries.get(index)->setValue(value);
        return FALSE;
    }
    /// OWN: handed to list `entries`; deleted in `TreeMap::clear` or `TreeMap::remove`.
    _TreeMapEntry<K, V> *entry = new _TreeMapEntry<K, V>(key, value);
    if ( index == entries.size() ) {
        entries.add(entry);
    }
    else {
        entries.add(index, entry);
    }
    return TRUE;
}

template <class K, class V>
V &
TreeMap<K, V>::putIfAbsent(const K &key, const V &value)
{
    long index = lowerBound(key);
    if ( index < entries.size() && !_naturalOrderLess(key, entries.get(index)->getKey()) ) {
        return entries.get(index)->getValue();
    }
    /// OWN: handed to list `entries`; deleted in `TreeMap::clear` or `TreeMap::remove`.
    _TreeMapEntry<K, V> *entry = new _TreeMapEntry<K, V>(key, value);
    if ( index == entries.size() ) {
        entries.add(entry);
    }
    else {
        entries.add(index, entry);
    }
    return entry->getValue();
}

template <class K, class V>
BOOLEAN
TreeMap<K, V>::remove(const K &key)
{
    long index = indexOf(key);
    if ( index < 0 ) {
        return FALSE;
    }
    delete entries.get(index);
    entries.remove(index);
    return TRUE;
}

template <class K, class V>
TreeSet<K>
TreeMap<K, V>::keySet() const
{
    TreeSet<K> keys;
    for ( long i = 0; i < entries.size(); i++ ) {
        keys.add(entries.get(i)->getKey());
    }
    return keys;
}

template <class K, class V>
ArrayList<V>
TreeMap<K, V>::values() const
{
    ArrayList<V> result;
    result.ensureCapacity(entries.size());
    for ( long i = 0; i < entries.size(); i++ ) {
        result.add(entries.get(i)->getValue());
    }
    return result;
}

#endif
