#include <stddef.h>
#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/HashMap.h"

/**
Initializes the storage (empty) with the bucket count of `other` and copies
its entries.
*/
template <class K, class V>
void
HashMap<K, V>::copyFrom(const HashMap<K, V> &other) {
    initialize(other.bucketCount <= 0 ? 16 : other.bucketCount);
    for ( long i = 0; i < other.bucketCount; i++ ) {
        /// BORROW: entry of `other`, or null at the end of its bucket; valid in this function;
        /// never deleted here.
        Entry *currentRef = other.buckets[i];
        while ( currentRef != NULL ) {
            put(currentRef->getKey(), currentRef->getValue());
            currentRef = currentRef->getNext();
        }
    }
}

template <class K, class V>
void
HashMap<K, V>::initialize(long initialBucketCount) {
    if ( initialBucketCount <= 0 ) {
        initialBucketCount = 16;
    }

    buckets = new Entry *[initialBucketCount];
    if ( buckets == NULL ) {
        bucketCount = 0;
        return;
    }

    bucketCount = initialBucketCount;
    for ( long i = 0; i < bucketCount; i++ ) {
        buckets[i] = NULL;
    }
}

template <class K, class V>
void
HashMap<K, V>::clear() {
    if ( buckets != NULL ) {
        for ( long i = 0; i < bucketCount; i++ ) {
            /// OWN: entry of a bucket of this map; deleted in this loop.
            Entry *current = buckets[i];
            while ( current != NULL ) {
                /// OWN: next entry of the bucket; deleted in the next turn of the loop.
                Entry *next = current->getNext();
                delete current;
                current = next;
            }
            buckets[i] = NULL;
        }
        delete[] buckets;
        buckets = NULL;
    }

    bucketCount = 0;
    elementCount = 0;
}

template <class K, class V>
long
HashMap<K, V>::size() const {
    return elementCount;
}

template <class K, class V>
BOOLEAN
HashMap<K, V>::isEmpty() const {
    return elementCount == 0;
}

template <class K, class V>
long
HashMap<K, V>::bucketIndexFor(const K &key) const {
    if ( bucketCount <= 0 ) {
        return 0;
    }
    const size_t hashValue = hashMapKey(key);
    return ((long)(hashValue % ((size_t)(bucketCount))));
}

template <class K, class V>
BOOLEAN
HashMap<K, V>::containsKey(const K &key) const {
    return tryGet(key, NULL);
}

template <class K, class V>
V *
HashMap<K, V>::get(const K &key) {
    if ( buckets == NULL || bucketCount <= 0 ) {
        return NULL;
    }

    const long index = bucketIndexFor(key);
    /// ARENA: entry of a bucket of this map; valid in this function.
    Entry *currentRef = buckets[index];
    while ( currentRef != NULL ) {
        if ( Objects<K>::equals(currentRef->getKey(), key) ) {
            return &currentRef->getValue();
        }
        currentRef = currentRef->getNext();
    }

    return NULL;
}

template <class K, class V>
const V *
HashMap<K, V>::get(const K &key) const {
    if ( buckets == NULL || bucketCount <= 0 ) {
        return NULL;
    }

    const long index = bucketIndexFor(key);
    /// ARENA: entry of a bucket of this map; valid in this function.
    Entry *currentRef = buckets[index];
    while ( currentRef != NULL ) {
        if ( Objects<K>::equals(currentRef->getKey(), key) ) {
            return &currentRef->getValue();
        }
        currentRef = currentRef->getNext();
    }

    return NULL;
}

template <class K, class V>
BOOLEAN
HashMap<K, V>::tryGet(const K &key, V *valueOutRef) const {
    if ( buckets == NULL || bucketCount <= 0 ) {
        return FALSE;
    }

    const long index = bucketIndexFor(key);
    /// ARENA: entry of a bucket of this map; valid in this function.
    Entry *currentRef = buckets[index];
    while ( currentRef != NULL ) {
        if ( Objects<K>::equals(currentRef->getKey(), key) ) {
            if ( valueOutRef != NULL ) {
                *valueOutRef = currentRef->getValue();
            }
            return TRUE;
        }
        currentRef = currentRef->getNext();
    }

    return FALSE;
}

template <class K, class V>
V
HashMap<K, V>::getOrDefault(const K &key, const V &defaultValue) const {
    V value = defaultValue;
    if ( tryGet(key, &value) ) {
        return value;
    }
    return defaultValue;
}

template <class K, class V>
void
HashMap<K, V>::rehash(long newBucketCount) {
    if ( newBucketCount <= bucketCount || buckets == NULL ) {
        return;
    }

    /// OWN: handed to `buckets`.
    Entry **newBuckets = new Entry *[newBucketCount];
    if ( newBuckets == NULL ) {
        return;
    }
    long i;
    for ( i = 0; i < newBucketCount; i++ ) {
        newBuckets[i] = NULL;
    }

    for ( i = 0; i < bucketCount; i++ ) {
        /// BORROW: `nextRef`, element of `buckets`; valid in this function; never deleted here.
        Entry *currentRef = buckets[i];
        while ( currentRef != NULL ) {
            /// ARENA: next entry of the old bucket, moved in the next turn; still owned by this
            /// map.
            Entry *nextRef = currentRef->getNext();
            const size_t hashValue = hashMapKey(currentRef->getKey());
            const long newIndex = ((long)(hashValue % ((size_t)(newBucketCount))));
            currentRef->setNext(newBuckets[newIndex]);
            newBuckets[newIndex] = currentRef;
            currentRef = nextRef;
        }
    }

    delete[] buckets;
    buckets = newBuckets;
    bucketCount = newBucketCount;
}

template <class K, class V>
BOOLEAN
HashMap<K, V>::put(const K &key, const V &value) {
    if ( buckets == NULL || bucketCount <= 0 ) {
        initialize(16);
        if ( buckets == NULL ) {
            return FALSE;
        }
    }

    const long index = bucketIndexFor(key);
    /// ARENA: entry of a bucket of this map; valid in this function.
    Entry *currentRef = buckets[index];
    while ( currentRef != NULL ) {
        if ( Objects<K>::equals(currentRef->getKey(), key) ) {
            currentRef->setValue(value);
            return TRUE;
        }
        currentRef = currentRef->getNext();
    }

    /// OWN: handed to its bucket in `buckets`; deleted in `HashMap::clear` or `HashMap::remove`.
    Entry *entry = new Entry(key, value, buckets[index]);
    if ( entry == NULL ) {
        return FALSE;
    }
    buckets[index] = entry;
    elementCount++;

    const float maxElements = ((float)(bucketCount)) * maxLoadFactor;
    if ( ((float)(elementCount)) > maxElements ) {
        rehash(bucketCount * 2);
    }
    return TRUE;
}

template <class K, class V>
BOOLEAN
HashMap<K, V>::remove(const K &key) {
    if ( buckets == NULL || bucketCount <= 0 ) {
        return FALSE;
    }

    const long index = bucketIndexFor(key);
    /// OWN: entry of a bucket of this map; deleted in this function when it has the key.
    Entry *current = buckets[index];
    /// BORROW: `current`; valid in this function; never deleted here.
    Entry *previousRef = NULL;
    while ( current != NULL ) {
        if ( Objects<K>::equals(current->getKey(), key) ) {
            if ( previousRef == NULL ) {
                buckets[index] = current->getNext();
            } else {
                previousRef->setNext(current->getNext());
            }
            delete current;
            elementCount--;
            return TRUE;
        }
        previousRef = current;
        current = current->getNext();
    }

    return FALSE;
}

