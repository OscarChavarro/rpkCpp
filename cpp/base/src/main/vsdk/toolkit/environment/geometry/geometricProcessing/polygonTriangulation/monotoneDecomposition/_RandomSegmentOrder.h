#ifndef __RANDOM_SEGMENT_ORDER__
#define __RANDOM_SEGMENT_ORDER__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/monotoneDecomposition/_Construct.h"
/**
Step 1 of [SEID1991].3: random order of the segments.
*/
class _RandomSegmentOrder {
  private:
    static int nextPermutationIndex;
    static long seed;
    static java::ArrayList<int> segmentPermutation;
    static double randomUnit();

  public:
    /**
    Every order is equally likely, as far as the generator allows ([SEID1991].4).
    The sequence starts again for each polygon, so that the triangles of a
    polygon do not depend on the ones triangulated before.
    */
    static int generateRandomOrdering(int n);
    static int chooseSegment(void);
};

#endif
