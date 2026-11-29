package vsdk.toolkit.environment.geometry.boundingVolumeHierarchy;

import vsdk.toolkit.environment.geometry.spatialIndex.SpatialIndexWorkspace;

/**
Scratch of the `GridTriangleHierarchy` queries of one thread: the
workspace of the grid query (without mailbox) and the reusable triangle
test. Caller-owned and reusable, never shared between concurrent queries.
*/
public final class GridTraversalWorkspace {
    private final SpatialIndexWorkspace indexWorkspace;
    private final _GridTriangleRayTest triangleTest;

    public GridTraversalWorkspace()
    {
        // No mailbox: nothing grows with the mesh (see GridTriangleHierarchy)
        indexWorkspace = new SpatialIndexWorkspace(0);
        triangleTest = new _GridTriangleRayTest();
    }

    /** @return the workspace of the grid query */
    public SpatialIndexWorkspace getIndexWorkspace()
    {
        return indexWorkspace;
    }

    _GridTriangleRayTest getTriangleTest()
    {
        return triangleTest;
    }
}
