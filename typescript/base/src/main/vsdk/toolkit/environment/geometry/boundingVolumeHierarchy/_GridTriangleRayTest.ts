import type { Ray } from "../element/Ray.js";
import type { PrimitiveRayTest } from "../spatialIndex/PrimitiveRayTest.js";
import { TriangleAccelerationStructure } from "./TriangleAccelerationStructure.js";

/**
The exact test of the grid query of `GridTriangleHierarchy`:
`Triangle.intersectRay` on one triangle, accepted when strictly closer than
the hit so far, or at the same parameter with a lower triangle index (the
brute force tie rule). Keeps the face coordinates of the accepted hit.
Reused through a `GridTraversalWorkspace`: `reset` starts a query.
*/
export class _GridTriangleRayTest implements PrimitiveRayTest {
    private ray: Ray | null;
    private positions: ArrayLike<number> | null;
    private indexes: ArrayLike<number> | null;
    private readonly rayParameter: number[] = [0];
    private readonly u: number[] = [0];
    private readonly v: number[] = [0];

    public best: number;
    public bestU: number;
    public bestV: number;

    public constructor() {
        this.ray = null;
        this.positions = null;
        this.indexes = null;
        this.best = -1;
        this.bestU = 0;
        this.bestV = 0;
    }

    /** Starts a query of the ray against the triangles of a mesh */
    public reset(inRay: Ray, inPositions: ArrayLike<number>, inIndexes: ArrayLike<number>): void {
        this.ray = inRay;
        this.positions = inPositions;
        this.indexes = inIndexes;
        this.best = -1;
        this.bestU = 0;
        this.bestV = 0;
    }

    public test(primitive: number, minimumT: number, maximumT: number, hitT: number[]): boolean {
        if (
            !TriangleAccelerationStructure.testTriangle(
                this.ray!,
                this.positions!,
                this.indexes!,
                primitive,
                this.rayParameter,
                this.u,
                this.v,
            )
        ) {
            return false;
        }
        const t = this.rayParameter[0]!;
        if (t < minimumT || t > maximumT) {
            return false;
        }
        if (t === maximumT && !(this.best >= 0 && primitive < this.best)) {
            return false;
        }
        this.best = primitive;
        this.bestU = this.u[0]!;
        this.bestV = this.v[0]!;
        hitT[0] = t;
        return true;
    }
}
