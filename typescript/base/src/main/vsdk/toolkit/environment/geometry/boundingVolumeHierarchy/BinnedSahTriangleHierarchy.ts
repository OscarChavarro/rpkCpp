import { Entity } from "../../../common/Entity.js";
//= References:                                                             =
//= [WALD2007] Wald, Ingo. "On fast Construction of SAH-based Bounding      =
//=     Volume Hierarchies". Proceedings of the 2007 IEEE Symposium on      =
//=     Interactive Ray Tracing, 2007, pp. 33-40.                           =

import { ArrayList } from "../../../../../java/util/ArrayList.js";
import type { RaytraceCounters } from "../../../common/statistics/RaytraceCounters.js";
import { RaytraceStatistics } from "../../../common/statistics/RaytraceStatistics.js";
import { Vector3Dd } from "../../../common/linealAlgebra/Vector3Dd.js";
import type { Ray } from "../element/Ray.js";
import { Triangle } from "../element/Triangle.js";
import type { RayQueryWorkspace } from "../RayQueryWorkspace.js";
import { BinnedSahHierarchy } from "./BinnedSahHierarchy.js";
import { BinnedSahTraversalWorkspace } from "./BinnedSahTraversalWorkspace.js";
import { TriangleAccelerationStructure } from "./TriangleAccelerationStructure.js";
import { TriangleMeshAccelerationMethod } from "./TriangleMeshAccelerationMethod.js";

/**
`TriangleMeshAccelerationMethod.WALD2007_BINNED_SAH` for the triangles of
one mesh (the bottom level): a `BinnedSahHierarchy` ([WALD2007].3) over the
padded triangle boxes.

Exactness: the leaves keep a copy of their triangle vertices in leaf order
(as the triangle buffer of the shader, for memory locality), the leaf test
is `Triangle.intersectRay` over the same values, a node is skipped only
when its entry is strictly beyond the closest hit, and ties go to the
lowest triangle index: the result is the brute force one.
*/
export class BinnedSahTriangleHierarchy extends TriangleAccelerationStructure {
    private readonly hierarchy: BinnedSahHierarchy;
    // Nine values per triangle, in leaf order; frozen by `build`
    private leafVertices: Float64Array;

    public constructor();
    /** Deep copy (cpp implicit copy constructor) */
    public constructor(other: BinnedSahTriangleHierarchy);
    public constructor(other?: BinnedSahTriangleHierarchy) {
        if (other === undefined) {
            super();
            this.hierarchy = new BinnedSahHierarchy();
            this.leafVertices = new Float64Array(0);
            return;
        }
        super(other);
        this.hierarchy = new BinnedSahHierarchy(other.hierarchy);
        this.leafVertices = this.getArrayAllocator().allocateFloat64(other.leafVertices.length);
        this.leafVertices.set(other.leafVertices);
    }

    public getMethod(): TriangleMeshAccelerationMethod {
        return TriangleMeshAccelerationMethod.WALD2007_BINNED_SAH;
    }

    public build(positions: ArrayLike<number>, indexes: ArrayLike<number>): void {
        const primitiveCount = Math.trunc(indexes.length / 3);
        this.recordBuiltMesh(positions, indexes);

        // [WALD2007].3.2 Initial setup: the box of every triangle, computed once.
        const boxes = new ArrayList<number>(6 * (primitiveCount > 0 ? primitiveCount : 1));
        const lo: number[] = [0, 0, 0];
        const hi: number[] = [0, 0, 0];
        for (let i = 0; i < primitiveCount; i++) {
            TriangleAccelerationStructure.triangleBox(positions, indexes, i, lo, hi);
            for (let a = 0; a < 3; a++) {
                boxes.add(lo[a]!);
            }
            for (let a = 0; a < 3; a++) {
                boxes.add(hi[a]!);
            }
        }
        this.hierarchy.setArrayAllocator(this.getArrayAllocator());
        this.hierarchy.build(boxes);

        // Triangle vertices in leaf order, as the triangle buffer of the shader.
        const order = this.hierarchy.getPrimitiveOrder();
        const leafVertices = this.getArrayAllocator().allocateFloat64(9 * primitiveCount);
        for (let i = 0; i < primitiveCount; i++) {
            const triangle = order[i]!;
            for (let k = 0; k < 3; k++) {
                const vertex = indexes[triangle * 3 + k]!;
                leafVertices[9 * i + 3 * k] = positions[vertex * 3]!;
                leafVertices[9 * i + 3 * k + 1] = positions[vertex * 3 + 1]!;
                leafVertices[9 * i + 3 * k + 2] = positions[vertex * 3 + 2]!;
            }
        }
        this.leafVertices = leafVertices;
    }

    public firstHit(
        ray: Ray,
        positions: ArrayLike<number>,
        indexes: ArrayLike<number>,
        outT: number[],
        outU: number[],
        outV: number[],
        outTriangle: number[],
        workspace?: RayQueryWorkspace | null,
    ): boolean {
        if (this.builtTriangleCount <= 0 || this.hierarchy.getNodeCount() === 0) {
            return false;
        }
        const scratch = workspace ? workspace.getBinnedSah() : new BinnedSahTraversalWorkspace();
        const level = BinnedSahTraversalWorkspace.TRIANGLE_LEVEL;
        const statistics: RaytraceCounters | null = workspace ? workspace.getStatistics() : null;
        const slab = scratch.getRaySlab(level, ray);
        const bounds = this.hierarchy.getNodeBounds();
        const links = this.hierarchy.getNodeLinks();
        const orderArray = this.hierarchy.getPrimitiveOrder();
        const vertices = this.leafVertices;

        // Same initial bound and tie rule as the brute force loop.
        let bestT = 1e308;
        let bestU = 0;
        let bestV = 0;
        let best = -1;

        const rootDistance = slab.entry(bounds, 0, bestT);
        if (rootDistance < 0.0) {
            RaytraceStatistics.recordPrimitiveLevelTraversal(statistics, 0, 0);
            return false;
        }
        // Counted locally, reported once: no shared write per node.
        let nodeVisits = 0;
        let triangleTests = 0;
        // Traversal of casTraverseBlas (computeAccelerationStructure.glsl),
        // specialized for triangles: no virtual call per leaf entry.
        const nodeStack = scratch.getNodeStack(level);
        const distanceStack = scratch.getDistanceStack(level);
        let sp = 0;
        nodeStack[sp] = 0;
        distanceStack[sp] = rootDistance;
        sp++;

        const t: number[] = [0];
        const u: number[] = [0];
        const v: number[] = [0];
        while (sp > 0) {
            sp--;
            // Strictly farther than the closest hit: nothing there can win, not
            // even a tie (which needs t == bestT).
            if (distanceStack[sp]! > bestT) {
                continue;
            }
            const node = nodeStack[sp]!;
            const leftOrFirst = links[2 * node]!;
            const count = links[2 * node + 1]!;
            nodeVisits++;
            if (count > 0) {
                triangleTests += count;
                for (let i = leftOrFirst; i < leftOrFirst + count; i++) {
                    const p = 9 * i;
                    const v0 = new Vector3Dd(vertices[p]!, vertices[p + 1]!, vertices[p + 2]!);
                    const v1 = new Vector3Dd(vertices[p + 3]!, vertices[p + 4]!, vertices[p + 5]!);
                    const v2 = new Vector3Dd(vertices[p + 6]!, vertices[p + 7]!, vertices[p + 8]!);
                    if (!Triangle.intersectRay(ray, v0, v1, v2, t, u, v)) {
                        continue;
                    }
                    const triangle = orderArray[i]!;
                    if (t[0]! < bestT || (t[0] === bestT && best >= 0 && triangle < best)) {
                        bestT = t[0]!;
                        bestU = u[0]!;
                        bestV = v[0]!;
                        best = triangle;
                    }
                }
                continue;
            }
            let left = leftOrFirst;
            let right = left + 1;
            let dl = slab.entry(bounds, left, bestT);
            let dr = slab.entry(bounds, right, bestT);
            // Push the farther child first, so the nearer one is visited first.
            if (dl >= 0.0 && dr >= 0.0 && dl < dr) {
                const swapNode = left;
                left = right;
                right = swapNode;
                const swapDistance = dl;
                dl = dr;
                dr = swapDistance;
            }
            if (sp + 2 > BinnedSahHierarchy.STACK_SIZE) {
                // Unreachable with MAXIMUM_DEPTH < STACK_SIZE; never give a
                // wrong answer if it happens.
                RaytraceStatistics.recordPrimitiveLevelTraversal(statistics, nodeVisits, triangleTests);
                return TriangleAccelerationStructure.firstHitBruteForce(
                    ray,
                    positions,
                    indexes,
                    outT,
                    outU,
                    outV,
                    outTriangle,
                    workspace ?? null,
                );
            }
            if (dl >= 0.0) {
                nodeStack[sp] = left;
                distanceStack[sp] = dl;
                sp++;
            }
            if (dr >= 0.0) {
                nodeStack[sp] = right;
                distanceStack[sp] = dr;
                sp++;
            }
        }
        RaytraceStatistics.recordPrimitiveLevelTraversal(statistics, nodeVisits, triangleTests);
        if (best < 0) {
            return false;
        }
        outT[0] = bestT;
        outU[0] = bestU;
        outV[0] = bestV;
        outTriangle[0] = best;
        return true;
    }

    public copy(): TriangleAccelerationStructure {
        return new BinnedSahTriangleHierarchy(this);
    }

    public getNodeCount(): number {
        return this.hierarchy.getNodeCount();
    }

    public getDepth(): number {
        return this.hierarchy.getDepth();
    }

    public override getSizeInBytes(): number {
        return (
            super.getSizeInBytes() +
            this.hierarchy.getSizeInBytes() +
            this.leafVertices.length * Entity.DOUBLE_SIZE_IN_BYTES +
            2 * Entity.POINTER_SIZE_IN_BYTES
        );
    }

    public getHierarchy(): BinnedSahHierarchy {
        return this.hierarchy;
    }
}

TriangleAccelerationStructure.installBinnedSahTriangleHierarchyFactory(() => new BinnedSahTriangleHierarchy());
