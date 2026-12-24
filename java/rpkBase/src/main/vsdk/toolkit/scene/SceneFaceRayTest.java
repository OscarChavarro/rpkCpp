package vsdk.toolkit.scene;

import vsdk.toolkit.environment.geometry.element.PlanarFace;
import vsdk.toolkit.environment.geometry.element.PlanarFaceTable;
import vsdk.toolkit.environment.geometry.element.Ray;
import vsdk.toolkit.environment.geometry.elements.RayExclusionSet;
import vsdk.toolkit.environment.geometry.elements.RayHitFlag;
import vsdk.toolkit.environment.geometry.elements.RpkRayHit;
import vsdk.toolkit.environment.geometry.spatialIndex.PrimitiveRangeRayTest;
import vsdk.toolkit.environment.scene.PreparedScene;

/**
RenderPark's exact face test as the range test of a VITRAL SceneRayQuery:
primitive i is face i of the scene's face table, with the
answer of Patch.intersect on the original ray, flags and exclusions, so an
index answer is decided by the same arithmetic as the voxel grid's, the
exclusions included (a face below an excluded geometry is rejected by its
face-index range, plan decision D5).

The faces are read from a PlanarFaceTable, in the order of
PreparedScene.getPrimitiveAt, not from their patches: the patch
is visited only by the few rays that cross its face, to look for it in the
exclusions, and the hit record is filled once, with the final hit, by
storeHit.

One object per query.

Java adaptation: the scene query keeps one in its workspace and sets it up
for each query with `set`, so a query allocates no test object (one
workspace, so one test, per thread). The filter of the faces, a lambda in
C++, is this same object (`accepts`).
*/
public final class SceneFaceRayTest implements PrimitiveRangeRayTest, PlanarFaceTable.Filter {
    private final Scene scene;
    private final PreparedScene preparedScene;
    private final PlanarFaceTable faces;
    private Ray ray;
    private boolean acceptFront;
    private boolean acceptBack;
    private RayExclusionSet exclusions;
    private final PlanarFace.RayHit accepted;
    private final PlanarFaceTable.Scratch scratch;

    public SceneFaceRayTest(
        Scene inScene,
        PreparedScene inPreparedScene,
        PlanarFaceTable inFaces,
        Ray inRay,
        int inHitFlags,
        RayExclusionSet inExclusions) {
        scene = inScene;
        preparedScene = inPreparedScene;
        faces = inFaces;
        accepted = new PlanarFace.RayHit();
        scratch = new PlanarFaceTable.Scratch();
        set(inRay, inHitFlags, inExclusions);
    }

    public void set(Ray inRay, int inHitFlags, RayExclusionSet inExclusions) {
        ray = inRay;
        acceptFront = (inHitFlags & RayHitFlag.FRONT) != 0;
        acceptBack = (inHitFlags & RayHitFlag.BACK) != 0;
        exclusions = inExclusions;
    }

    /** See PlanarFaceTable.rangeHit */
    @Override
    public boolean accepts(int face) {
        final int primitive = preparedScene.getPrimitiveAt(face);
        return !exclusions.excludesFace(primitive) && !exclusions.excludesPatch(scene.getFace(primitive));
    }

    /** See SceneRayQuery.closestHitInRanges */
    @Override
    public boolean testRange(int first, int count, double minimumT, double[] inOutBestT, boolean anyHit, int[] position) {
        final int face = faces.rangeHit(first, count, ray.getOrigin(), ray.getDirection(), acceptFront, acceptBack,
            minimumT, inOutBestT, anyHit, this, accepted, scratch);
        if (face < 0) {
            return false;
        }
        position[0] = face;
        return true;
    }

    /** Fills in the hit record of the face the query answered */
    public void storeHit(int primitive, RpkRayHit hitStore) {
        scene.getFace(primitive).recordHit(accepted, hitStore);
    }
}
