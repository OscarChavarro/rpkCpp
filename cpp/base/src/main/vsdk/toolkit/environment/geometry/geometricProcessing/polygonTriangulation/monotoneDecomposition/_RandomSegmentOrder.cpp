#include <cmath>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/monotoneDecomposition/_RandomSegmentOrder.h"
static const long INITIAL_SEED = 19910308L;

int _RandomSegmentOrder::nextPermutationIndex;
long _RandomSegmentOrder::seed = INITIAL_SEED;
java::ArrayList<int> _RandomSegmentOrder::segmentPermutation;

double _RandomSegmentOrder::randomUnit() {
    // Park-Miller "minimal standard" sequence, the same in every port:
    // seed = 16807*seed mod (2^31 - 1), without overflowing 32 bits.
    seed = 16807L * (seed % 127773L) - 2836L * (seed / 127773L);
    if (seed <= 0L) {
        seed += 2147483647L;
    }
    return (double)seed / 2147483647.0;
}

int _RandomSegmentOrder::generateRandomOrdering(int n) {
    int i;

    seed = INITIAL_SEED;
    nextPermutationIndex = 1;
    segmentPermutation.clear();
    segmentPermutation.ensureCapacity(n + 1);
    for (i = 0; i <= n; i++) {
        segmentPermutation.add(i);
    }

    for (i = 1; i < n; i++) {
        int other = i + (int)floor(randomUnit() * (n + 1 - i));
        int segment = segmentPermutation.get(other);
        segmentPermutation.get(other) = segmentPermutation.get(i);
        segmentPermutation.get(i) = segment;
    }
    return 0;
}

int _RandomSegmentOrder::chooseSegment(void) {
    return segmentPermutation.get(nextPermutationIndex++);
}
