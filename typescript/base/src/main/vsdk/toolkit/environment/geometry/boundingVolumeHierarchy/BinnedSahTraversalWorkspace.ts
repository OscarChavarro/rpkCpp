import type { RaytraceCounters } from "../../../common/statistics/RaytraceCounters.js";
import type { Ray } from "../element/Ray.js";
import { BinnedSahHierarchy } from "./BinnedSahHierarchy.js";
import type { BinnedSahInstanceHierarchy } from "./BinnedSahInstanceHierarchy.js";
import type { BinnedSahInstanceVisitor } from "./BinnedSahInstanceVisitor.js";
import type { BinnedSahLeafVisitor } from "./BinnedSahLeafVisitor.js";
import { _BinnedSahInstanceAdapter } from "./_BinnedSahInstanceAdapter.js";
import { _BinnedSahNeverStoppingVisitor } from "./_BinnedSahNeverStoppingVisitor.js";

/**
Scratch of the `BinnedSahHierarchy` traversals of one thread: a node stack
and a distance stack of `BinnedSahHierarchy.STACK_SIZE` entries, and the
slab of the ray, for each nesting level of a query (a traversal over the
instances of a scene calls the traversal over the meshes of a group, which
calls the traversal over the triangles of a mesh).

Caller-owned and reusable: one workspace per thread, never shared between
concurrent queries, so the hierarchies are only read by their queries. A
query without a workspace creates a temporary one (cold callers only).

As in Java, the storage of a level is allocated by its first use, so that a
temporary workspace costs what the stacks of one traversal cost; the
workspace also keeps the objects the traversal reuses where cpp uses locals
(the holders of the counters and the visitor adapters).
*/
export class BinnedSahTraversalWorkspace {
    /** Level of a traversal over the instances of a scene */
    public static readonly INSTANCE_LEVEL = 0;
    /** Level of a traversal over the meshes of a group */
    public static readonly MESH_LEVEL = 1;
    /** Level of a traversal over the triangles of a mesh */
    public static readonly TRIANGLE_LEVEL = 2;
    /** Number of levels */
    public static readonly LEVELS = 3;

    private readonly nodeStacks: (Int32Array | null)[];
    private readonly distanceStacks: (Float64Array | null)[];
    private readonly slabs: (BinnedSahHierarchy.RaySlab | null)[];
    // Java and TypeScript only: holders and adapters of the traversal (cpp: locals)
    private readonly nodeVisits: (number[] | null)[];
    private readonly entryTests: (number[] | null)[];
    private readonly neverStoppingVisitors: (_BinnedSahNeverStoppingVisitor | null)[];
    private readonly instanceAdapters: (_BinnedSahInstanceAdapter | null)[];
    private readonly statistics: RaytraceCounters | null;

    /**
    Java has two constructors; the one without counters gives a workspace
    whose traversals report to `RaytraceStatistics` (a temporary one, or one
    kept by a `SpatialIndexWorkspace`).
    @param inStatistics counters the traversals report to (those of the
    owning `RayQueryWorkspace`), or null for `RaytraceStatistics`
    */
    public constructor(inStatistics: RaytraceCounters | null = null) {
        this.statistics = inStatistics;
        const levels = BinnedSahTraversalWorkspace.LEVELS;
        this.nodeStacks = new Array<Int32Array | null>(levels).fill(null);
        this.distanceStacks = new Array<Float64Array | null>(levels).fill(null);
        this.slabs = new Array<BinnedSahHierarchy.RaySlab | null>(levels).fill(null);
        this.nodeVisits = new Array<number[] | null>(levels).fill(null);
        this.entryTests = new Array<number[] | null>(levels).fill(null);
        this.neverStoppingVisitors = new Array<_BinnedSahNeverStoppingVisitor | null>(levels).fill(null);
        this.instanceAdapters = new Array<_BinnedSahInstanceAdapter | null>(levels).fill(null);
    }

    /** @return counters of the traversals, or null for `RaytraceStatistics` */
    public getStatistics(): RaytraceCounters | null {
        return this.statistics;
    }

    /** @return the node stack of a level (`STACK_SIZE` entries) */
    public getNodeStack(level: number): Int32Array {
        let stack = this.nodeStacks[level] ?? null;
        if (stack === null) {
            stack = new Int32Array(BinnedSahHierarchy.STACK_SIZE);
            this.nodeStacks[level] = stack;
        }
        return stack;
    }

    /** @return the distance stack of a level (`STACK_SIZE` entries) */
    public getDistanceStack(level: number): Float64Array {
        let stack = this.distanceStacks[level] ?? null;
        if (stack === null) {
            stack = new Float64Array(BinnedSahHierarchy.STACK_SIZE);
            this.distanceStacks[level] = stack;
        }
        return stack;
    }

    /** @return the slab of a level, set to the given ray */
    public getRaySlab(level: number, ray: Ray): BinnedSahHierarchy.RaySlab {
        let slab = this.slabs[level] ?? null;
        if (slab === null) {
            slab = new BinnedSahHierarchy.RaySlab();
            this.slabs[level] = slab;
        }
        slab.set(ray);
        return slab;
    }

    /** One-element node visit counter of a level, set to zero (Java package
    private) */
    public clearedNodeVisits(level: number): number[] {
        let holder = this.nodeVisits[level] ?? null;
        if (holder === null) {
            holder = [0];
            this.nodeVisits[level] = holder;
        }
        holder[0] = 0;
        return holder;
    }

    /** One-element leaf entry counter of a level, set to zero (Java package
    private) */
    public clearedEntryTests(level: number): number[] {
        let holder = this.entryTests[level] ?? null;
        if (holder === null) {
            holder = [0];
            this.entryTests[level] = holder;
        }
        holder[0] = 0;
        return holder;
    }

    /** The adapter of a closest hit visitor of a level, set to it (Java
    package private) */
    public neverStoppingVisitor(level: number, visitor: BinnedSahLeafVisitor): _BinnedSahNeverStoppingVisitor {
        let adapter = this.neverStoppingVisitors[level] ?? null;
        if (adapter === null) {
            adapter = new _BinnedSahNeverStoppingVisitor();
            this.neverStoppingVisitors[level] = adapter;
        }
        adapter.setVisitor(visitor);
        return adapter;
    }

    /** The instance adapter of a level, set to a query (Java package
    private) */
    public instanceAdapter(
        level: number,
        owner: BinnedSahInstanceHierarchy,
        worldRay: Ray,
        visitor: BinnedSahInstanceVisitor,
    ): _BinnedSahInstanceAdapter {
        let adapter = this.instanceAdapters[level] ?? null;
        if (adapter === null) {
            adapter = new _BinnedSahInstanceAdapter();
            this.instanceAdapters[level] = adapter;
        }
        adapter.set(owner, worldRay, visitor);
        return adapter;
    }
}
