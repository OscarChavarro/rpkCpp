#ifndef __BINNED_SAH_TRAVERSAL_WS__
#define __BINNED_SAH_TRAVERSAL_WS__

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/BinnedSahHierarchy.h"

/**
Scratch of the `BinnedSahHierarchy` traversals of one thread: a node stack
and a distance stack of `BinnedSahHierarchy::STACK_SIZE` entries for each
nesting level of a query (a traversal over the instances of a scene calls
the traversal over the meshes of a group, which calls the traversal over the
triangles of a mesh).

Caller-owned and reusable: one workspace per thread, never shared between
concurrent queries, so the hierarchies are only read by their queries. A
query without a workspace (NULL) uses a temporary one (cold callers only).

C++ port note: the temporary workspaces of the queries are allocated in the
heap, not on the stack (32 KB in the DOS programs).
*/
class RaytraceCounters;

class BinnedSahTraversalWorkspace {
  public:
    enum {
        /** Level of a traversal over the instances of a scene */
        INSTANCE_LEVEL = 0,
        /** Level of a traversal over the meshes of a group */
        MESH_LEVEL = 1,
        /** Level of a traversal over the triangles of a mesh */
        TRIANGLE_LEVEL = 2,
        /** Number of levels */
        LEVELS = 3
    };

  private:
    int nodeStacks[LEVELS][BinnedSahHierarchy::STACK_SIZE];
    double distanceStacks[LEVELS][BinnedSahHierarchy::STACK_SIZE];
    RaytraceCounters *statistics;

  public:
    /** A workspace whose traversals report to `RaytraceStatistics` (a
    temporary one, or one kept by a `SpatialIndexWorkspace`) */
    BinnedSahTraversalWorkspace();
    /**
    @param inStatistics counters the traversals report to (those of the
    owning `RayQueryWorkspace`), or null for `RaytraceStatistics`
    (C++ port note: two constructors instead of a default argument, as
    Turbo C++ has no `explicit`)
    */
    BinnedSahTraversalWorkspace(RaytraceCounters *inStatistics);

    /** @return counters of the traversals, or null for `RaytraceStatistics` */
    RaytraceCounters *getStatistics() const;

    /** @return the node stack of a level (`STACK_SIZE` entries) */
    int *getNodeStack(int level);

    /** @return the distance stack of a level (`STACK_SIZE` entries) */
    double *getDistanceStack(int level);
};

#endif
