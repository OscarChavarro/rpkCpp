#ifndef __STOCHASTIC_RAYTRACING_PATH__
#define __STOCHASTIC_RAYTRACING_PATH__

#include "vsdk/toolkit/raycasting/stochasticRaytracing/StochasticRaytracingPathNode.h"

/**
A full path, basically an array of 'numberOfNodes' path nodes
*/
class StochasticRaytracingPath {
  public:
    int numberOfNodes;
    int nodesAllocated;
    StochasticRaytracingPathNode *nodes;

    StochasticRaytracingPath();
};

inline
StochasticRaytracingPath::StochasticRaytracingPath(): numberOfNodes(), nodesAllocated(), nodes() {
}

#endif
