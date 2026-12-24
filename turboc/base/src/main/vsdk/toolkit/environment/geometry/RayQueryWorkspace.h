#ifndef __RAY_QUERY_WORKSPACE__
#define __RAY_QUERY_WORKSPACE__

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/common/statistics/RaytraceCounters.h"
#include "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/BinnedSahTraversalWorkspace.h"
#include "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/GridTraversalWorkspace.h"
#include "vsdk/toolkit/environment/geometry/spatialIndex/SpatialIndexWorkspace.h"

/**
Scratch of the ray queries of one thread (`doIntersectionFirstHit` with a
workspace): the traversal stacks of the bounding volume hierarchies, the
grid query state and the statistics counters of the thread
(`RaytraceCounters`, merged into `RaytraceStatistics` by the owner when its
work ends).

The query contract of the toolkit: geometries are read-only during a
parallel phase, the result of a query travels in the caller's `RayHit`, and
the scratch of a query belongs to the caller. A renderer thread creates one
workspace and passes it to every query it makes (`TraceWorkspace` holds the
one of a raytracing thread); a query without a workspace (NULL) uses
temporary scratch, which is meant for cold callers only. (Java also keeps
the reusable closest hit visitor of mesh groups here; in cpp it is a local
of the query.)
*/
class RayQueryWorkspace {
  private:
    // Declared first: binnedSah reports to it
    RaytraceCounters statistics;
    BinnedSahTraversalWorkspace binnedSah;
    GridTraversalWorkspace grid;
    SpatialIndexWorkspace spatialIndex;

  public:
    RayQueryWorkspace();
    /** Scratch holds nothing worth copying: a copy is new scratch, so the
    objects that keep one (`TraceWorkspace`) stay copyable */
    RayQueryWorkspace(const RayQueryWorkspace &other);
    RayQueryWorkspace &operator=(const RayQueryWorkspace &other);

    BinnedSahTraversalWorkspace &getBinnedSah();

    GridTraversalWorkspace &getGrid();

    /** @return the scratch of the index of a prepared scene */
    SpatialIndexWorkspace &getSpatialIndex();

    /** @return the statistics counters of the thread */
    RaytraceCounters &getStatistics();
};

#endif
