#ifndef __PRIMITIVE_RANGE_RAY_TEST__
#define __PRIMITIVE_RANGE_RAY_TEST__

#include "vsdk/toolkit/common/VSDK.h"

/**
Exact test of many primitives at once, in place of a `PrimitiveRayTest` call
per primitive: see `SceneRayQuery::closestHitInRanges`.

C++ port note: the cpp port has no such class, its queries are member
templates on the class of the range test. Legacy compilers have none, so here
the range tests extend this class, with one virtual call per range.
*/
class PrimitiveRangeRayTest {
  public:
    virtual ~PrimitiveRangeRayTest();

    /**
    Tests the primitives at the positions [first, first + count) of
    `PreparedScene::getPrimitiveAt`, in this order (the ties depend on it).
    @param minimumT smallest accepted ray parameter
    @param inOutBestT end of the query interval; receives the parameter of the
    accepted hit
    @param anyHit ends at the first accepted hit
    @param position receives the position of the accepted hit
    @return true if one was accepted
    */
    virtual BOOLEAN testRange(int first, int count, double minimumT, double &inOutBestT,
        BOOLEAN anyHit, int &position) = 0;
};

#endif
