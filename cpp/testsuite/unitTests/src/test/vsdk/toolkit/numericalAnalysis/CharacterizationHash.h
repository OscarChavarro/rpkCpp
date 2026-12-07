#ifndef __CHARACTERIZATION_HASH__
#define __CHARACTERIZATION_HASH__

#include <cstddef>

/**
FNV-1a 64-bit hash of a stream of values, by their bytes. The tests of the
numerical analysis classes compare long output streams against hashes taken
from the implementation before its immutable redesign (plan step 1c), so
any change of a single bit of output fails the test
*/
class CharacterizationHash {
  public:
    CharacterizationHash(): hash(1469598103934665603uLL) {
    }

    void addDouble(double x) {
        addBytes(&x, sizeof(x));
    }

    void addUnsigned(unsigned x) {
        addBytes(&x, sizeof(x));
    }

    void addUnsignedLongLong(unsigned long long x) {
        addBytes(&x, sizeof(x));
    }

    unsigned long long getHash() const {
        return hash;
    }

  private:
    unsigned long long hash;

    void addBytes(const void *data, size_t size) {
        const unsigned char *bytes = static_cast<const unsigned char *>(data);
        for ( size_t i = 0; i < size; i++ ) {
            hash ^= bytes[i];
            hash *= 1099511628211uLL;
        }
    }
};

#endif
