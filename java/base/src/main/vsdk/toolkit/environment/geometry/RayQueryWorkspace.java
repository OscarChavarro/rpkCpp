package vsdk.toolkit.environment.geometry;

import vsdk.toolkit.common.statistics.RaytraceCounters;
import vsdk.toolkit.environment.geometry.boundingVolumeHierarchy.BinnedSahTraversalWorkspace;
import vsdk.toolkit.environment.geometry.boundingVolumeHierarchy.GridTraversalWorkspace;
import vsdk.toolkit.environment.geometry.surface.TriangleMeshGroupClosestHit;

/**
Scratch of the ray queries of one thread (`doIntersectionFirstHit` with a
workspace): the traversal stacks of the bounding volume hierarchies, the
grid query state, the reusable closest hit visitor of mesh groups and the
statistics counters of the thread (`RaytraceCounters`, merged into
`RaytraceStatistics` by the owner when its work ends).

The query contract of the toolkit: geometries are read-only during a
parallel phase, the result of a query travels in the caller's `RayHit`, and
the scratch of a query belongs to the caller. A renderer thread creates one
workspace and passes it to every query it makes (`TraceWorkspace` holds the
one of a raytracing thread); a query without a workspace (null) creates
temporary scratch, which is meant for cold callers only.
*/
public final class RayQueryWorkspace {
    private final BinnedSahTraversalWorkspace binnedSah;
    private final GridTraversalWorkspace grid;
    private final TriangleMeshGroupClosestHit meshGroupClosestHit;
    private final RaytraceCounters statistics;

    public RayQueryWorkspace()
    {
        statistics = new RaytraceCounters();
        binnedSah = new BinnedSahTraversalWorkspace(statistics);
        grid = new GridTraversalWorkspace();
        meshGroupClosestHit = new TriangleMeshGroupClosestHit();
    }

    public BinnedSahTraversalWorkspace getBinnedSah()
    {
        return binnedSah;
    }

    public GridTraversalWorkspace getGrid()
    {
        return grid;
    }

    public TriangleMeshGroupClosestHit getMeshGroupClosestHit()
    {
        return meshGroupClosestHit;
    }

    /** @return the statistics counters of the thread */
    public RaytraceCounters getStatistics()
    {
        return statistics;
    }
}
