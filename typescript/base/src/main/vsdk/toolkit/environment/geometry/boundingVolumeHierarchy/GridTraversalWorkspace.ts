import { SpatialIndexWorkspace } from "../spatialIndex/SpatialIndexWorkspace.js";
import { _GridTriangleRayTest } from "./_GridTriangleRayTest.js";

/**
Scratch of the `GridTriangleHierarchy` queries of one thread: the
workspace of the grid query (without mailbox) and the reusable triangle
test. Caller-owned and reusable, never shared between concurrent queries.
*/
export class GridTraversalWorkspace {
    private readonly indexWorkspace: SpatialIndexWorkspace;
    private readonly triangleTest: _GridTriangleRayTest;

    public constructor() {
        // No mailbox: nothing grows with the mesh (see GridTriangleHierarchy)
        this.indexWorkspace = new SpatialIndexWorkspace(0);
        this.triangleTest = new _GridTriangleRayTest();
    }

    /** @return the workspace of the grid query */
    public getIndexWorkspace(): SpatialIndexWorkspace {
        return this.indexWorkspace;
    }

    /** Java package private */
    public getTriangleTest(): _GridTriangleRayTest {
        return this.triangleTest;
    }
}
