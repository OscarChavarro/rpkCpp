#ifndef __VERTEX_CHAIN__
#define __VERTEX_CHAIN__

#include "vsdk/toolkit/common/linealAlgebra/Vector2Dd.h"
class _VertexChain {
  public:
    enum { SLOT_COUNT = 4 };

    Vector2Dd point;
    int adjacentVertexIndices[SLOT_COUNT];
    int chainNodeIndicesByAdjacency[SLOT_COUNT];
    int adjacencySlotCount;

    _VertexChain() : point(), adjacencySlotCount(0)
    {
        for (int i = 0; i < SLOT_COUNT; i++) {
            adjacentVertexIndices[i] = 0;
            chainNodeIndicesByAdjacency[i] = 0;
        }
    }
};

#endif
