#ifndef __OCTREE_CHILD__
#define __OCTREE_CHILD__

#include "vsdk/toolkit/environment/geometry/patchHierarchy/RpkGeometry.h"

class OctreeChild {
  public:
    RpkGeometry *geometry;
    double distance;
};

#endif
