#ifndef __RAYTRACE_STATISTICS__
#define __RAYTRACE_STATISTICS__

#include "vsdk/toolkit/common/VSDK.h"

/**
Counters of the CPU ray tracer, enabled with the system property
`vsdk.raytrace.stats` (see `System::setProperty`, read the first time
the statistics are used) or with `setEnabled`. Disabled, every `record`
call is one test of a flag.

Acceleration structure counters follow the two levels of
`doc/flatBinaryTreeContract.md`, with the same meaning as the GPU counters
of the Vulkan 1.4 compute path (`VulkanComputeTraversalCounters`):

- instance level: hierarchies whose leaves hold meshes or transformed
  instances (`BinnedSahHierarchy::traverseClosest`, used by
  `TriangleMeshGroup` and `BinnedSahInstanceHierarchy`);
- primitive level: hierarchies whose leaves hold triangles
  (`BinnedSahTriangleHierarchy`), and the brute force loop (no nodes, every
  triangle tested).

A node visit is a node taken from the traversal stack and not skipped (its
box was entered before the closest hit); an entry / primitive test is one
leaf element handed to its test.

Counters are atomic, so parallel tracing gives exact totals; traversals add
their counts once per query, not once per node. The ray and traversal counts
of a query with a `RayQueryWorkspace` go to the `RaytraceCounters` of the
workspace instead (nothing shared is written per ray) and reach these totals
through `merge`; the static `record` calls remain for the callers without a
workspace (cold callers, and the `RayHit` and geometry detail counters).
*/
class RaytraceCounters;

class RaytraceStatistics {
public:
    static BOOLEAN isEnabled();
    /** Overrides the system property; call it before tracing starts */
    static void setEnabled(BOOLEAN enabled);
    static void reset();

    static void recordPrimaryRay();
    static void recordShadowRay();
    static void recordReflectionRay();
    static void recordSceneTraversal();
    static void recordObjectIntersectionTest();
    static void recordRayWithT();
    static void recordRayHitInstance();
    static void recordHitInfoClone();
    static void recordGeometryDetailComputation();

    /** One query of an instance level hierarchy */
    static void recordInstanceLevelTraversal(long int nodeVisits, long int entryTests);
    /** One query of a primitive level hierarchy (or brute force loop) */
    static void recordPrimitiveLevelTraversal(long int nodeVisits, long int primitiveTests);

    /** `recordInstanceLevelTraversal` into the counters of a workspace, or
    into the totals when there are none (a temporary workspace) */
    /// BORROW: `countersRef`: valid during the call; never deleted here.
    static void recordInstanceLevelTraversal(RaytraceCounters *countersRef,
        long int nodeVisits, long int entryTests);
    /** `recordPrimitiveLevelTraversal` into the counters of a workspace, or
    into the totals when there are none (a temporary workspace) */
    /// BORROW: `countersRef`: valid during the call; never deleted here.
    static void recordPrimitiveLevelTraversal(RaytraceCounters *countersRef,
        long int nodeVisits, long int primitiveTests);
    /** Adds the counters of a thread to the totals and clears them: one
    write per counter, when the work of the thread ends */
    static void merge(RaytraceCounters &counters);

    static long long getPrimaryRays();
    static long long getShadowRays();
    static long long getInstanceLevelTraversals();
    static long long getInstanceLevelNodeVisits();
    static long long getInstanceLevelEntryTests();
    static long long getPrimitiveLevelTraversals();
    static long long getPrimitiveLevelNodeVisits();
    static long long getPrimitiveLevelPrimitiveTests();

    static void printSummary();

private:
    RaytraceStatistics() {}
};

#endif
