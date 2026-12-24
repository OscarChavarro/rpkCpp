package vsdk.toolkit.scene;

import vsdk.toolkit.environment.geometry.boundingVolumeHierarchy.AxisAlignedBoundingBox;
import java.util.ArrayList;

import vsdk.toolkit.environment.geometry.element.PlanarFaceTable;
import vsdk.toolkit.environment.geometry.element.Ray;
import vsdk.toolkit.environment.geometry.elements.Patch;
import vsdk.toolkit.environment.geometry.elements.RayExclusionSet;
import vsdk.toolkit.environment.geometry.elements.RpkRayHit;
import vsdk.toolkit.environment.geometry.elements.RayHitFlag;
import vsdk.toolkit.environment.geometry.spatialIndex.SpatialGroupTree;
import vsdk.toolkit.environment.geometry.spatialIndex.SpatialIndexWorkspace;
import vsdk.toolkit.environment.geometry.spatialIndex.SpatialQueryResult;
import vsdk.toolkit.environment.geometry.patchHierarchy.Compound;
import vsdk.toolkit.environment.geometry.patchHierarchy.RpkGeometry;
import vsdk.toolkit.environment.scene.PreparedScene;
import vsdk.toolkit.environment.scene.SceneIndexMethod;
import vsdk.toolkit.environment.scene.SceneRayQuery;

/**
The scene's visibility query: the nearest (or, with RayHitFlag.ANY, some)
face that a ray hits within an interval, through the spatial index chosen by
a SceneAccelerationMethod. Faces are the entries of the scene's face table;
the exact face test, flags and exclusions are RenderPark's Patch.intersect
for every method, so the methods differ only in which faces they test.
An ANY query may return another blocker with each method; its visibility
answer is the same.

Shared, read-only after construction: intersect writes only to the hit
record and the workspace it is given. Built after the face table; a change
of the scene geometry requires a new query.

This class is the adapter between the RenderPark scene and the geometric
kernel of VITRAL: it bakes the face table into a PreparedScene and a table of
their planes and vertices (PlanarFaceTable), and asks its
questions with SceneRayQuery. Primitive i is face i, and i is also its opaque
material index: the material is the one of that face.
*/
public final class SceneQuery {
    private final Scene scene;
    private final SceneAccelerationMethod method;
    private final PreparedScene preparedScene;
    private final PlanarFaceTable faces;

    private static void boxValues(AxisAlignedBoundingBox box, double[] values) {
        values[0] = box.getMin().x();
        values[1] = box.getMin().y();
        values[2] = box.getMin().z();
        values[3] = box.getMax().x();
        values[4] = box.getMax().y();
        values[5] = box.getMax().z();
    }

    /**
    Adds the members of a geometry of the cluster hierarchy to its group, in the
    order RenderPark's original grid visited them: the children of a compound, the patches
    (as their face indices) of any other geometry
    */
    private static void addMembers(SpatialGroupTree tree, int group, RpkGeometry geometry) {
        if (geometry.isCompound()) {
            ArrayList<RpkGeometry> children = ((Compound)geometry).children;
            for (int i = 0; children != null && i < children.size(); i++) {
                RpkGeometry child = children.get(i);
                double[] box = new double[6];
                boxValues(child.boundingBox, box);
                addMembers(tree, tree.addGroup(group, child.bounded ? box : null), child);
            }
            return;
        }
        ArrayList<Patch> patches = RpkGeometry.patchListReference(geometry);
        for (int i = 0; patches != null && i < patches.size(); i++) {
            tree.addPrimitive(group, patches.get(i).getFaceIndex());
        }
    }

    public SceneQuery(Scene inScene, SceneAccelerationMethod inMethod) {
        scene = inScene;
        method = inMethod;
        preparedScene = new PreparedScene();
        faces = new PlanarFaceTable();
        prepare();
    }

    /**
    Bakes the faces and the index of the method. The boxes of the faces are padded
    by the face tolerance plus a relative margin, so that each contains every point
    the face test may accept; the grid gets the unpadded boxes (it pads them as
    RenderPark's grid did) and the cluster hierarchy as its tree of groups.
    */
    private void prepare() {
        FaceBoundsTable faceBounds = scene.getFaceBounds();
        final int numberOfFaces = faceBounds.getNumberOfFaces();

        for (int i = 0; i < numberOfFaces; i++) {
            AxisAlignedBoundingBox bounds = faceBounds.get(i);
            final double extent = bounds.maxExtent();
            final double tolerance = scene.getFace(i).getTolerance();
            double[] box = new double[6];
            boxValues(bounds, box);
            for (int axis = 0; axis < 3; axis++) {
                final double magnitude = Math.max(Math.abs(box[axis]), Math.abs(box[axis + 3]));
                final double padding = tolerance + 1e-4 * extent + 1e-5 * magnitude;
                box[axis] -= padding;
                box[axis + 3] += padding;
            }
            preparedScene.addPrimitive(0, box, i);
        }

        if (method == SceneAccelerationMethod.VOXEL_ACCELERATION) {
            ArrayList<Double> rawBoxes = new ArrayList<>(6 * numberOfFaces);
            double[] box = new double[6];
            for (int i = 0; i < numberOfFaces; i++) {
                boxValues(faceBounds.get(i), box);
                for (int k = 0; k < 6; k++) {
                    rawBoxes.add(box[k]);
                }
            }
            RpkGeometry root = scene.clusteredRootGeometry;
            double[] rootBox = new double[6];
            boxValues(root.boundingBox, rootBox);
            SpatialGroupTree tree = new SpatialGroupTree(rawBoxes, rootBox);
            addMembers(tree, 0, root);
            preparedScene.buildGridIndex(tree);
        }
        else {
            preparedScene.buildIndex(method == SceneAccelerationMethod.WALD2007_ACCELERATION
                ? SceneIndexMethod.WALD2007_BINNED_SAH : SceneIndexMethod.BRUTE_FORCE);
        }
        // In the order of the leaves, so a leaf is a range of the table
        for (int i = 0; i < numberOfFaces; i++) {
            faces.addFace(scene.getFace(preparedScene.getPrimitiveAt(i)).getFace());
        }
        faces.close();
    }

    /** The option name of a method: voxel, wald2007, bruteforce */
    public static String methodName(SceneAccelerationMethod method) {
        switch (method) {
            case VOXEL_ACCELERATION:
                return "voxel";
            case WALD2007_ACCELERATION:
                return "wald2007";
            case BRUTE_FORCE_ACCELERATION:
                return "bruteforce";
            default:
                return "unknown";
        }
    }

    /** The method of an option name; null when the name is none of them */
    public static SceneAccelerationMethod methodFromName(String name) {
        if (name == null) {
            return null;
        }
        SceneAccelerationMethod[] methods = new SceneAccelerationMethod[] {
            SceneAccelerationMethod.VOXEL_ACCELERATION,
            SceneAccelerationMethod.WALD2007_ACCELERATION,
            SceneAccelerationMethod.BRUTE_FORCE_ACCELERATION
        };
        for (int i = 0; i < 3; i++) {
            if (name.equals(methodName(methods[i]))) {
                return methods[i];
            }
        }
        return null;
    }

    public SceneAccelerationMethod getMethod() {
        return method;
    }

    public PreparedScene getPreparedScene() {
        return preparedScene;
    }

    /**
    As RenderPark's original grid query: returns hitStore filled with the
    accepted hit and sets maximumDistance[0] to its distance, or returns null
    and leaves both unchanged when no face is hit in
    [minimumDistance, maximumDistance[0]]
    */
    public RpkRayHit intersect(
        Ray ray,
        double minimumDistance,
        double[] maximumDistance,
        int hitFlags,
        RpkRayHit hitStore,
        RayExclusionSet exclusions,
        SceneQueryWorkspace workspace) {
        SceneFaceRayTest test = workspace.getFaceRayTest(scene, preparedScene, faces);
        test.set(ray, hitFlags, exclusions);
        final Ray indexRay = Ray.fromAffine(ray.getOrigin(), ray.getDirection());
        SpatialIndexWorkspace indexWorkspace = workspace.getIndexWorkspace();
        final SpatialQueryResult result = (hitFlags & RayHitFlag.ANY) != 0
            ? SceneRayQuery.anyHitInRanges(preparedScene, indexRay, minimumDistance, maximumDistance[0], test, indexWorkspace)
            : SceneRayQuery.closestHitInRanges(preparedScene, indexRay, minimumDistance, maximumDistance[0], test, indexWorkspace);
        if (!result.hasHit()) {
            return null;
        }
        test.storeHit(result.getPrimitive(), hitStore);
        maximumDistance[0] = result.getParameter();
        return hitStore;
    }
}
