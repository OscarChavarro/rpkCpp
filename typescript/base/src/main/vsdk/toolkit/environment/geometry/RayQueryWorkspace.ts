import { RaytraceCounters } from "../../common/statistics/RaytraceCounters.js";
import { BinnedSahTraversalWorkspace } from "./boundingVolumeHierarchy/BinnedSahTraversalWorkspace.js";
import { GridTraversalWorkspace } from "./boundingVolumeHierarchy/GridTraversalWorkspace.js";
import { TriangleMeshGroupClosestHit } from "./surface/TriangleMeshGroupClosestHit.js";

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
export class RayQueryWorkspace {
    private readonly binnedSah: BinnedSahTraversalWorkspace;
    private readonly grid: GridTraversalWorkspace;
    private readonly meshGroupClosestHit: TriangleMeshGroupClosestHit;
    private readonly statistics: RaytraceCounters;

    public constructor() {
        this.statistics = new RaytraceCounters();
        this.binnedSah = new BinnedSahTraversalWorkspace(this.statistics);
        this.grid = new GridTraversalWorkspace();
        this.meshGroupClosestHit = new TriangleMeshGroupClosestHit();
    }

    public getBinnedSah(): BinnedSahTraversalWorkspace {
        return this.binnedSah;
    }

    public getGrid(): GridTraversalWorkspace {
        return this.grid;
    }

    public getMeshGroupClosestHit(): TriangleMeshGroupClosestHit {
        return this.meshGroupClosestHit;
    }

    /** @return the statistics counters of the thread */
    public getStatistics(): RaytraceCounters {
        return this.statistics;
    }
}
