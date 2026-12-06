#ifndef CONSTEXPR
#define CONSTEXPR const
#endif

#ifndef __DENSITY_HIT_LIST__
#define __DENSITY_HIT_LIST__

#include "vsdk/toolkit/raycasting/bidirectionalRaytracing/DensityHitArray.h"

class DensityHitList {
    #define DHL_ARRAY_SIZE 20

  protected:
    DensityHitArray *first;
    DensityHitArray *last;
    int numHits;
    int cacheLowerLimit;
    DensityHitArray *cacheCurrent;

  public:
    DensityHitList();
    ~DensityHitList();
    void add(const DensityHit &hit);
    int storedHits() const;
    DensityHit operator[](int i);
};

inline int
DensityHitList::storedHits() const {
    return numHits;
}

#endif
