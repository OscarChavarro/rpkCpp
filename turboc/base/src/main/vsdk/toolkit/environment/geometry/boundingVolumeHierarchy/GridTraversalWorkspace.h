#ifndef __GRID_TRAVERSAL_WORKSPACE__
#define __GRID_TRAVERSAL_WORKSPACE__

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/environment/geometry/spatialIndex/SpatialIndexWorkspace.h"

/**
Scratch of the `GridTriangleHierarchy` queries of one thread: the
workspace of the grid query (without mailbox). Caller-owned and reusable,
never shared between concurrent queries. (Java also keeps the reusable
triangle test here; in cpp it is a local of the query.)
*/
class GridTraversalWorkspace {
  private:
    SpatialIndexWorkspace indexWorkspace;

  public:
    GridTraversalWorkspace();

    /** @return the workspace of the grid query */
    SpatialIndexWorkspace &getIndexWorkspace();
};

#endif
