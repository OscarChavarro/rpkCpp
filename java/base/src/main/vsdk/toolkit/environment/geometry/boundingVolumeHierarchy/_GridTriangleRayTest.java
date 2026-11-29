package vsdk.toolkit.environment.geometry.boundingVolumeHierarchy;

import vsdk.toolkit.environment.geometry.element.Ray;
import vsdk.toolkit.environment.geometry.spatialIndex.PrimitiveRayTest;

/**
The exact test of the grid query of `GridTriangleHierarchy`:
`Triangle.intersectRay` on one triangle, accepted when strictly closer than
the hit so far, or at the same parameter with a lower triangle index (the
brute force tie rule). Keeps the face coordinates of the accepted hit.
Reused through a `GridTraversalWorkspace`: `reset` starts a query.
*/
class _GridTriangleRayTest implements PrimitiveRayTest {
    private Ray ray;
    private double[] positions;
    private int[] indexes;
    private final double[] rayParameter = new double[1];
    private final double[] u = new double[1];
    private final double[] v = new double[1];

    int best;
    double bestU;
    double bestV;

    _GridTriangleRayTest()
    {
        ray = null;
        positions = null;
        indexes = null;
        best = -1;
        bestU = 0;
        bestV = 0;
    }

    /** Starts a query of the ray against the triangles of a mesh */
    void reset(Ray inRay, double[] inPositions, int[] inIndexes)
    {
        ray = inRay;
        positions = inPositions;
        indexes = inIndexes;
        best = -1;
        bestU = 0;
        bestV = 0;
    }

    @Override
    public boolean test(int primitive, double minimumT, double maximumT, double[] hitT)
    {
        if ( !TriangleAccelerationStructure.testTriangle(ray, positions, indexes, primitive, rayParameter, u, v) ) {
            return false;
        }
        if ( rayParameter[0] < minimumT || rayParameter[0] > maximumT ) {
            return false;
        }
        if ( rayParameter[0] == maximumT && !(best >= 0 && primitive < best) ) {
            return false;
        }
        best = primitive;
        bestU = u[0];
        bestV = v[0];
        hitT[0] = rayParameter[0];
        return true;
    }
}
