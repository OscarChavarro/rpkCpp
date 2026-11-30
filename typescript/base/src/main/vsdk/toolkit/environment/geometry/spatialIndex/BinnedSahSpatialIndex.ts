//= References:                                                             =
//= [WALD2007] Wald, Ingo. "On fast Construction of SAH-based Bounding      =
//=     Volume Hierarchies". Proceedings of the 2007 IEEE Symposium on      =
//=     Interactive Ray Tracing, 2007, pp. 33-40.                           =

import { ArrayList } from "../../../../../java/util/ArrayList.js";
import type { ArrayAllocator } from "../../../common/memoryManagement/ArrayAllocator.js";
import { HeapArrayAllocator } from "../../../common/memoryManagement/HeapArrayAllocator.js";
import { BinnedSahHierarchy } from "../boundingVolumeHierarchy/BinnedSahHierarchy.js";
import { BinnedSahTraversalWorkspace } from "../boundingVolumeHierarchy/BinnedSahTraversalWorkspace.js";
import type { BinnedSahStoppingLeafVisitor } from "../boundingVolumeHierarchy/BinnedSahStoppingLeafVisitor.js";
import type { Ray } from "../element/Ray.js";
import type { PrimitiveRayTest } from "./PrimitiveRayTest.js";
import { SpatialIndex } from "./SpatialIndex.js";
import type { SpatialIndexWorkspace } from "./SpatialIndexWorkspace.js";
import { SpatialQueryMode } from "./SpatialQueryMode.js";
import { SpatialQueryResult } from "./SpatialQueryResult.js";

/** Leaf visitor of one query: runs the caller's exact test */
class _QueryVisitor implements BinnedSahStoppingLeafVisitor {
    private readonly test: PrimitiveRayTest;
    private readonly minimumT: number;
    private readonly anyHit: boolean;
    private result: SpatialQueryResult;
    private tests: number;
    private readonly hitT: number[] = [0];

    public constructor(inTest: PrimitiveRayTest, inMinimumT: number, inAnyHit: boolean) {
        this.test = inTest;
        this.minimumT = inMinimumT;
        this.anyHit = inAnyHit;
        this.result = new SpatialQueryResult();
        this.tests = 0;
    }

    public visit(primitive: number, inOutBestT: number[]): boolean {
        this.tests++;
        if (this.test.test(primitive, this.minimumT, inOutBestT[0]!, this.hitT)) {
            inOutBestT[0] = this.hitT[0]!;
            this.result = new SpatialQueryResult(primitive, this.hitT[0]!);
            return this.anyHit;
        }
        return false;
    }

    public getResult(): SpatialQueryResult {
        return this.result;
    }

    public getTests(): number {
        return this.tests;
    }
}

/**
The flat arrays of a built `BinnedSahSpatialIndex` (`describe`), from which
`attach` makes an index without building it again: the arrays of its
hierarchy (see `BinnedSahHierarchy.attach`), the unbounded flag of every
primitive and the unbounded primitives in their list order. A structured
clone value: over shared memory, it gives a worker the index another realm
built.
*/
export type BinnedSahSpatialIndexArrays = {
    readonly numberOfPrimitives: number;
    readonly nodeBounds: Float64Array;
    readonly nodeLinks: Int32Array;
    readonly primitiveOrder: Int32Array;
    readonly unbounded: Uint8Array;
    readonly unboundedPrimitives: Int32Array;
};

/**
`SpatialIndex` over a `BinnedSahHierarchy` ([WALD2007]): the binned SAH
builder and its nearest-first traversal, through
`BinnedSahHierarchy.traverse`, which can stop at the first accepted hit and
counts into the workspace instead of `RaytraceStatistics`.

Unbounded primitives are kept out of the hierarchy, on an explicit list that
every query tests first, in list order. Candidates of the hierarchy come in
traversal order, so with hits at equal parameters the accepted one depends on
the caller's tie rule; ANY_HIT stops at the first accepted candidate.

TypeScript adaptation: the unbounded flags are a `Uint8Array` of the
allocator (Java and cpp: a list), and `describe` and `attach` (no Java or cpp
counterpart, as `ObjectGraphTransfer`) carry a built index to a worker over
shared memory: the attached index traverses the same arrays, so its queries
visit the same candidates in the same order and give the same results.
*/
export class BinnedSahSpatialIndex extends SpatialIndex {
    private readonly hierarchy: BinnedSahHierarchy;
    private readonly unboundedPrimitives: ArrayList<number>;
    private readonly unbounded: Uint8Array;
    private readonly numberOfPrimitives: number;

    /**
    @param boxes six values per primitive (lo x, y, z, hi x, y, z), padded by
    the caller; the box of an unbounded primitive is ignored
    @param inUnboundedPrimitives ids of the primitives without a box
    @param maximumLeafSize as in `BinnedSahHierarchy.build`
    @param inArrayAllocator allocator of the arrays of the hierarchy (Java
    overloads the constructor without it: the heap)
    */
    public constructor(
        boxes: ArrayList<number>,
        inUnboundedPrimitives: ArrayList<number>,
        maximumLeafSize?: number,
        inArrayAllocator?: ArrayAllocator,
    );
    /** The index of `attach` (TypeScript only) */
    public constructor(arrays: BinnedSahSpatialIndexArrays);
    public constructor(
        boxesOrArrays: ArrayList<number> | BinnedSahSpatialIndexArrays,
        inUnboundedPrimitives: ArrayList<number> = new ArrayList<number>(),
        maximumLeafSize: number = BinnedSahHierarchy.DEFAULT_MAXIMUM_LEAF_SIZE,
        inArrayAllocator: ArrayAllocator = HeapArrayAllocator.getInstance(),
    ) {
        super();
        this.unboundedPrimitives = new ArrayList<number>();
        if (!(boxesOrArrays instanceof ArrayList)) {
            const arrays = boxesOrArrays;
            if (arrays.unbounded.length !== arrays.numberOfPrimitives) {
                throw new Error("BinnedSahSpatialIndex.attach: unbounded flags of another number of primitives");
            }
            this.hierarchy = BinnedSahHierarchy.attach(arrays.nodeBounds, arrays.nodeLinks, arrays.primitiveOrder);
            this.unbounded = arrays.unbounded;
            this.numberOfPrimitives = arrays.numberOfPrimitives;
            for (let i = 0; i < arrays.unboundedPrimitives.length; i++) {
                this.unboundedPrimitives.add(arrays.unboundedPrimitives[i]!);
            }
            return;
        }

        const boxes = boxesOrArrays;
        this.hierarchy = new BinnedSahHierarchy();
        this.hierarchy.setArrayAllocator(inArrayAllocator);
        this.numberOfPrimitives = Math.trunc(boxes.size() / 6);
        this.unbounded = inArrayAllocator.allocateUint8(this.numberOfPrimitives);
        for (let i = 0; i < inUnboundedPrimitives.size(); i++) {
            const primitive = inUnboundedPrimitives.get(i);
            if (primitive >= 0 && primitive < this.numberOfPrimitives && this.unbounded[primitive] === 0) {
                this.unbounded[primitive] = 1;
                this.unboundedPrimitives.add(primitive);
            }
        }

        // An unbounded primitive gets an empty box: the hierarchy never reaches it
        const boundedBoxes = new ArrayList<number>();
        for (let i = 0; i < this.numberOfPrimitives; i++) {
            for (let k = 0; k < 6; k++) {
                boundedBoxes.add(this.unbounded[i] !== 0 ? (k < 3 ? 1.0 : -1.0) : boxes.get(6 * i + k));
            }
        }
        this.hierarchy.build(boundedBoxes, maximumLeafSize);
    }

    /**
    The flat arrays of this index, for `attach`. Arrays already in shared
    memory (an index built with a `SharedArrayAllocator`) are given as they
    are; the others are copied to arrays of `inArrayAllocator`.
    TypeScript only.
    @param inArrayAllocator allocator of the copies (normally a
    `SharedArrayAllocator`)
    */
    public describe(inArrayAllocator: ArrayAllocator): BinnedSahSpatialIndexArrays {
        const unboundedPrimitives = inArrayAllocator.allocateInt32(this.unboundedPrimitives.size());
        for (let i = 0; i < this.unboundedPrimitives.size(); i++) {
            unboundedPrimitives[i] = this.unboundedPrimitives.get(i);
        }
        return {
            numberOfPrimitives: this.numberOfPrimitives,
            nodeBounds: BinnedSahSpatialIndex.sharedFloat64(this.hierarchy.getNodeBounds(), inArrayAllocator),
            nodeLinks: BinnedSahSpatialIndex.sharedInt32(this.hierarchy.getNodeLinks(), inArrayAllocator),
            primitiveOrder: BinnedSahSpatialIndex.sharedInt32(this.hierarchy.getPrimitiveOrder(), inArrayAllocator),
            unbounded: BinnedSahSpatialIndex.sharedUint8(this.unbounded, inArrayAllocator),
            unboundedPrimitives,
        };
    }

    /**
    An index over the arrays of `describe`, without building it: the same
    traversal as the described index. TypeScript only.
    */
    public static attach(arrays: BinnedSahSpatialIndexArrays): BinnedSahSpatialIndex {
        return new BinnedSahSpatialIndex(arrays);
    }

    private static isShared(values: ArrayBufferView): boolean {
        return typeof SharedArrayBuffer !== "undefined" && values.buffer instanceof SharedArrayBuffer;
    }

    private static sharedFloat64(values: Float64Array, inArrayAllocator: ArrayAllocator): Float64Array {
        if (BinnedSahSpatialIndex.isShared(values)) {
            return values;
        }
        const copy = inArrayAllocator.allocateFloat64(values.length);
        copy.set(values);
        return copy;
    }

    private static sharedInt32(values: Int32Array, inArrayAllocator: ArrayAllocator): Int32Array {
        if (BinnedSahSpatialIndex.isShared(values)) {
            return values;
        }
        const copy = inArrayAllocator.allocateInt32(values.length);
        copy.set(values);
        return copy;
    }

    private static sharedUint8(values: Uint8Array, inArrayAllocator: ArrayAllocator): Uint8Array {
        if (BinnedSahSpatialIndex.isShared(values)) {
            return values;
        }
        const copy = inArrayAllocator.allocateUint8(values.length);
        copy.set(values);
        return copy;
    }

    public getNumberOfPrimitives(): number {
        return this.numberOfPrimitives;
    }

    public getWorkspaceSize(): number {
        return 0;
    }

    public getHierarchy(): BinnedSahHierarchy {
        return this.hierarchy;
    }

    public query(
        ray: Ray,
        minimumT: number,
        maximumT: number,
        mode: SpatialQueryMode,
        test: PrimitiveRayTest,
        workspace: SpatialIndexWorkspace,
    ): SpatialQueryResult {
        const anyHit = mode === SpatialQueryMode.ANY_HIT;
        const visitor = new _QueryVisitor(test, minimumT, anyHit);
        const bestT: number[] = [maximumT];

        let stopped = false;
        for (let i = 0; i < this.unboundedPrimitives.size() && !stopped; i++) {
            stopped = visitor.visit(this.unboundedPrimitives.get(i), bestT);
        }

        if (!stopped) {
            const nodeVisits: number[] = [0];
            const entryTests: number[] = [0];
            if (
                !this.hierarchy.traverse(
                    ray,
                    visitor,
                    bestT,
                    nodeVisits,
                    entryTests,
                    workspace.getTraversal(),
                    BinnedSahTraversalWorkspace.INSTANCE_LEVEL,
                )
            ) {
                // Stack overflow (not reachable while MAXIMUM_DEPTH < STACK_SIZE):
                // the bounded primitives are tested linearly instead
                for (let primitive = 0; primitive < this.numberOfPrimitives; primitive++) {
                    if (this.unbounded[primitive] === 0 && visitor.visit(primitive, bestT)) {
                        break;
                    }
                }
            }
            workspace.addNodeVisits(nodeVisits[0]!);
        }

        workspace.addPrimitiveTests(visitor.getTests());
        return visitor.getResult();
    }
}
