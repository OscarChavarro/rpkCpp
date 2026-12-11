package vsdk.toolkit.galerkin.shaftCulling;

import vsdk.toolkit.scene.FaceBoundsTable;
import java.util.ArrayList;

import vsdk.toolkit.common.memoryManagement.MemoryPool;
import vsdk.toolkit.environment.geometry.boundingVolumeHierarchy.AxisAlignedBoundingBox;
import vsdk.toolkit.environment.geometry.elements.Numeric;
import vsdk.toolkit.environment.geometry.element.Ray;
import vsdk.toolkit.common.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.elements.RayHitFlag;
import vsdk.toolkit.scene.ConvexPolygon;
import vsdk.toolkit.skin.Compound;
import vsdk.toolkit.skin.RpkGeometry;
import vsdk.toolkit.skin.GeometryClassId;
import vsdk.toolkit.environment.geometry.elements.Patch;
import vsdk.toolkit.skin.PatchSet;
import vsdk.toolkit.environment.geometry.elements.RayExclusionSet;
import vsdk.toolkit.environment.geometry.elements.RpkRayHit;

/**
References:

- [HAIN1991] Haines, E. A. and Wallace, J. R. "Shaft culling for efficient ray-traced radiosity",
  2nd Euro-graphics Workshop on Rendering, Barcelona, Spain, May 1991
*/

/**
The shaft is the region bounded by extent and referenceItem1 and referenceItem2 (if defined)
and on the negative side of the numberOfPlanesInSet.

Note: the name "Shaft" can be misleading. From [HAIN1991] it can be seen that this is more
a kind of convex envelope.
*/
public class Shaft {
    private static final RayExclusionSet NO_EXCLUSIONS = new RayExclusionSet();

    private static final MemoryPool<PatchSet> patchSetPool = new MemoryPool<>(() -> new PatchSet(null, Numeric.EPSILON));
    private static boolean patchSetPoolInitialized = false;

    private static final int MAX_SKIP_ELEMENTS = 2;
    // Maximum 16 numberOfPlanesInSet in plane-set: maximum 8 for a box-to-box shaft (see figure [HAIN1991].2),
    // maximum 2 times the total number of vertices for a patch-to-patch shaft
    private static final int SHAFT_MAX_PLANES = 16;
    private static final int NUMBER_OF_AXES = 3;
    private static final int MIN_MAX_DIMENSIONS = 2 * NUMBER_OF_AXES; // Bounds of a box: minimum then maximum corner
    private static final int NONE = -1;

    private final FaceBoundsTable faceBounds; // Owned by the scene; bounds of the culled patches

    private AxisAlignedBoundingBox referenceItem1; // Bounding boxes of the reference items
    private AxisAlignedBoundingBox referenceItem2;
    private AxisAlignedBoundingBox extentBoundingBox;
    private final ShaftPlane[] planeSet;
    private long numberOfPlanesInSet; // Number of planes in plane-set

    private final int[] patchIdsToOmit; // Geometries to be ignored during shaft culling, maximum 2
    private int numberOfGeometriesToOmit;
    private final int[] geometryIdsToAvoidOpening; // Geometries not to be opened during shaft culling, maximum 2
    private int numberOfGeometriesToAvoidOpen;

    private Vector3Dd center1; // The line segment from center1 to center2 is guaranteed to lay within the shaft
    private Vector3Dd center2;
    private boolean cut; // Full occlusion flag set when one patch cuts the shaft

    private static void lowerBoundContribution(double own, double other, double epsilon, boolean[] ownFlags, boolean[] otherFlags, int index) {
        if ( own < other ) {
            ownFlags[index] = true;
        } else {
            final double difference = own - other;
            if ( !(difference > -epsilon && difference < epsilon) ) {
                otherFlags[index] = true;
            }
        }
    }

    private static void upperBoundContribution(double own, double other, double epsilon, boolean[] ownFlags, boolean[] otherFlags, int index) {
        if ( own > other ) {
            ownFlags[index] = true;
        } else {
            final double difference = own - other;
            if ( !(difference > -epsilon && difference < epsilon) ) {
                otherFlags[index] = true;
            }
        }
    }

    /**
    Returns one of the six bounds of a box: bounds 0, 1 and 2 are the x, y and z
    components of its minimum corner, bounds 3, 4 and 5 those of its maximum corner
    */
    private static double boundValue(AxisAlignedBoundingBox box, int bound) {
        return bound < NUMBER_OF_AXES ? box.getMin().component(bound) : box.getMax().component(bound - NUMBER_OF_AXES);
    }

    /**
    Evaluates n . c + d for the corner c of the box nearest to the negative side of
    the plane: on each axis, the minimum bound where the normal is positive and the
    maximum bound elsewhere
    */
    private static double nearestCornerValue(ShaftPlane plane, AxisAlignedBoundingBox box) {
        final Vector3Dd min = box.getMin();
        final Vector3Dd max = box.getMax();
        return plane.n[0] * (plane.n[0] > 0.0 ? min.x() : max.x()) +
               plane.n[1] * (plane.n[1] > 0.0 ? min.y() : max.y()) +
               plane.n[2] * (plane.n[2] > 0.0 ? min.z() : max.z()) +
               plane.d;
    }

    /**
    Evaluates n . c + d for the corner c of the box farthest from the negative side
    of the plane, the one opposite to the nearest corner
    */
    private static double farthestCornerValue(ShaftPlane plane, AxisAlignedBoundingBox box) {
        final Vector3Dd min = box.getMin();
        final Vector3Dd max = box.getMax();
        return plane.n[0] * (plane.n[0] > 0.0 ? max.x() : min.x()) +
               plane.n[1] * (plane.n[1] > 0.0 ? max.y() : min.y()) +
               plane.n[2] * (plane.n[2] > 0.0 ? max.z() : min.z()) +
               plane.d;
    }

    /**
    For each of the six bounds of the boxes (indexed as in boundValue), flags in
    hasMinMax1 when box1 extends further than box2, and in hasMinMax2 when box2
    extends further by more than epsilon. These flags mark the culled edges of the
    extent box [HAIN1991]
    */
    private static void computeContributionFlags(
        AxisAlignedBoundingBox box1,
        AxisAlignedBoundingBox box2,
        boolean[] hasMinMax1,
        boolean[] hasMinMax2,
        double epsilon) {
        final Vector3Dd min1 = box1.getMin();
        final Vector3Dd min2 = box2.getMin();
        final Vector3Dd max1 = box1.getMax();
        final Vector3Dd max2 = box2.getMax();
        for ( int axis = 0; axis < NUMBER_OF_AXES; axis++ ) {
            final int upper = axis + NUMBER_OF_AXES;
            lowerBoundContribution(min1.component(axis), min2.component(axis), epsilon, hasMinMax1, hasMinMax2, axis);
            upperBoundContribution(max1.component(axis), max2.component(axis), epsilon, hasMinMax1, hasMinMax2, upper);
        }
    }

    private static void ensurePatchSetPoolInitialized() {
        if (!patchSetPoolInitialized) {
            patchSetPool.init(8L * 1024L * 1024L);
            patchSetPoolInitialized = true;
        }
    }

    private PatchSet createPatchSetWithPool(ArrayList<Patch> patches, double epsilon) {
        // The union of the face bounds, from the scene's table: the same box
        // RpkGeometry.patchListBounds computes from the vertices
        AxisAlignedBoundingBox patchBounds = AxisAlignedBoundingBox.empty();
        for ( int i = 0; patches != null && i < patches.size(); i++ ) {
            patchBounds = patchBounds.enclosing(faceBounds.get(patches.get(i).getFaceIndex()));
        }

        ensurePatchSetPoolInitialized();
        PatchSet patchSet = patchSetPool.allocate(1);
        if (patchSet == null) {
            if (patchSetPool.expand(1024)) {
                patchSet = patchSetPool.allocate(1);
            }
        }
        if (patchSet == null) {
            return new PatchSet(patches, patchBounds, epsilon);
        }
        patchSet.resetFrom(patches, patchBounds, epsilon);
        patchSet.setMemoryPoolManaged(true);
        return patchSet;
    }

    public Shaft(FaceBoundsTable inFaceBounds) {
        faceBounds = inFaceBounds;
        referenceItem1 = null;
        referenceItem2 = null;
        extentBoundingBox = AxisAlignedBoundingBox.empty();
        planeSet = new ShaftPlane[SHAFT_MAX_PLANES];
        for (int i = 0; i < planeSet.length; i++) {
            planeSet[i] = new ShaftPlane();
        }
        numberOfPlanesInSet = 0;
        patchIdsToOmit = new int[MAX_SKIP_ELEMENTS];
        geometryIdsToAvoidOpening = new int[MAX_SKIP_ELEMENTS];
        numberOfGeometriesToOmit = 0;
        numberOfGeometriesToAvoidOpen = 0;
        center1 = new Vector3Dd();
        center2 = new Vector3Dd();
        cut = false;
    }

    public static void freeCandidateList(ArrayList<RpkGeometry> candidateList) {
        // Only destroy geometries that were generated for shaft culling
        for (int i = candidateList != null ? candidateList.size() - 1 : -1; i >= 0; i--) {
            RpkGeometry geometry = candidateList.get(i);
            if (geometry != null && geometry.shaftCullGeometry) {
                RpkGeometry.destroy(geometry);
                if (geometry instanceof PatchSet) {
                    PatchSet patchSet = (PatchSet) geometry;
                    if (patchSet.isMemoryPoolManaged()) {
                        patchSetPool.free(1);
                    }
                }
            }
        }
        if (candidateList != null) {
            candidateList.clear();
        }
    }

    public boolean isCut() {
        return cut;
    }

    /**
    Marks a patch as to be omitted during shaft culling (the source or receiver of
    the interaction): cullPatches will not add it to the culled patch list, even if
    it overlaps or is inside the shaft
    */
    public void setShaftOmit(Patch patch) {
        patchIdsToOmit[numberOfGeometriesToOmit++] = patch.getId();
    }

    /**
    Marks a geometry as one not to be opened during shaft culling.
    */
    public void setShaftDontOpen(RpkGeometry geometry) {
        geometryIdsToAvoidOpening[numberOfGeometriesToAvoidOpen++] = geometry.id;
    }

    /**
    Constructs a shaft for two given bounding boxes.
    */
    public void constructFromBoundingBoxes(AxisAlignedBoundingBox boundingBox1, AxisAlignedBoundingBox boundingBox2, double epsilon) {
        numberOfGeometriesToOmit = 0;
        numberOfGeometriesToAvoidOpen = 0;
        cut = false;

        // 1. Obtain the bounding boxes for the reference items [HAIN1991]
        referenceItem1 = boundingBox1;
        referenceItem2 = boundingBox2;
        // Midpoints of the reference boxes define a line that is guaranteed to lay within the shaft
        center1 = boundingBox1.centroid();
        center2 = boundingBox2.centroid();

        // 2. Compute the extent bounding box containing both reference items [HAIN1991]
        boolean[] hasMinMax1 = new boolean[MIN_MAX_DIMENSIONS]; // Representation of culled edges for extent box
        boolean[] hasMinMax2 = new boolean[MIN_MAX_DIMENSIONS];
        for (int i = 0; i < MIN_MAX_DIMENSIONS; i++) {
            hasMinMax1[i] = false;
            hasMinMax2[i] = false;
        }

        extentBoundingBox = referenceItem1.enclosing(referenceItem2);
        computeContributionFlags(referenceItem1, referenceItem2, hasMinMax1, hasMinMax2, epsilon);

        // 3. Create the plane set between the two reference items' boxes [HAIN1991]
        int localPlaneIndex = 0;
        for (int i = 0; i < MIN_MAX_DIMENSIONS; i++) {
            if (!hasMinMax1[i]) {
                continue;
            }

            for (int j = 0; j < MIN_MAX_DIMENSIONS; j++) {
                // 3.1. Compute plane normal for marked borders
                int a = i % NUMBER_OF_AXES; // Directions
                int b = j % NUMBER_OF_AXES;

                if (!hasMinMax2[j] || a == b) {
                    // Same direction
                    continue;
                }

                double u1 = boundValue(referenceItem1, i);
                double v1 = boundValue(referenceItem1, j);
                double u2 = boundValue(referenceItem2, i);
                double v2 = boundValue(referenceItem2, j);

                double du;
                double dv;

                if ((i < NUMBER_OF_AXES) == (j < NUMBER_OF_AXES)) {
                    // Both bounds on the minimum corner, or both on the maximum one
                    du = v2 - v1;
                    dv = u1 - u2;
                }
                else {
                    // Normal must point outwards shaft
                    du = v1 - v2;
                    dv = u2 - u1;
                }

                // 3.2. Build the newly identified plane
                ShaftPlane localPlane = planeSet[localPlaneIndex];
                localPlane.n[a] = du;
                localPlane.n[b] = dv;
                localPlane.n[3 - a - b] = 0.0;
                localPlane.d = -(du * u1 + dv * v1);

                localPlaneIndex++;
            }
        }
        numberOfPlanesInSet = localPlaneIndex;
    }

    /**
    Tests a polygon with respect to the plane defined by the given normal and plane
    constant. Returns INSIDE if the polygon is totally on the negative side of
    the plane, OUTSIDE if the polygon is all on the positive side, OVERLAP
    if the polygon is cut by the plane and COPLANAR if the polygon lies on the
    plane within tolerance distance d*epsilon.
    */
    private static ShaftPlanePosition testPolygonWithRespectToPlane(ConvexPolygon polygon, Vector3Dd normal, double d, double epsilon) {
        boolean out = false; // out = there are positions on the positive side of the plane
        boolean in = false; // in  = there are positions on the negative side of the plane

        for (int i = 0; i < polygon.numberOfVertices; i++) {
            double e = normal.dotProduct(polygon.vertex[i]) + d;
            double tolerance = Math.abs(d) * epsilon + (epsilon) * polygon.vertex[i].manhattanLength();
            out |= (e > tolerance);
            in |= (e < -tolerance);
            if (out && in) {
                return ShaftPlanePosition.OVERLAP;
            }
        }

        if (out) {
            return ShaftPlanePosition.OUTSIDE;
        }
        return in ? ShaftPlanePosition.INSIDE : ShaftPlanePosition.COPLANAR;
    }

    /**
    Verifies whether the polygon is on the given side of the plane. Returns true if
    so, and false if not.
    */
    private static boolean verifyPolygonWithRespectToPlane(
        ConvexPolygon polygon,
        Vector3Dd normal,
        double d,
        ShaftPlanePosition side,
        double epsilon)
    {
        boolean out = false;
        boolean in = false;

        for (int i = 0; i < polygon.numberOfVertices; i++) {
            double e = normal.dotProduct(polygon.vertex[i]) + d;
            double tolerance = Math.abs(d) * epsilon + (epsilon) * polygon.vertex[i].manhattanLength();
            out |= e > tolerance;
            if (out && side == ShaftPlanePosition.INSIDE) {
                return false;
            }
            in |= e < -tolerance;
            if (in && side == ShaftPlanePosition.OUTSIDE) {
                return false;
            }
        }

        if (in) {
            if (side == ShaftPlanePosition.INSIDE) {
                return true;
            }
        }
        else if (out) {
            if (side == ShaftPlanePosition.OUTSIDE) {
                return true;
            }
        }
        return false;
    }

    /**
    Tests the position of a point with respect to a plane. Returns OUTSIDE if the point is
    on the positive side of the plane, INSIDE if on the negative side, and COPLANAR
    if the point is on the plane within tolerance distance d*epsilon.
    */
    private static ShaftPlanePosition testPointWithRespectToPlane(Vector3Dd p, Vector3Dd normal, double d, double epsilon) {
        double tolerance = Math.abs(d * epsilon) + (epsilon) * p.manhattanLength();
        double e = normal.dotProduct(p) + d;
        if (e < -tolerance) {
            return ShaftPlanePosition.INSIDE;
        }
        if (e > +tolerance) {
            return ShaftPlanePosition.OUTSIDE;
        }
        return ShaftPlanePosition.COPLANAR;
    }

    /**
    Compare two shaft planes. Returns 0 if they are the same and -1 or +1
    if not. It is assumed that plane normals are normalized.
    */
    private static int compareShaftPlanes(ShaftPlane plane1, ShaftPlane plane2, double epsilon) {
        // Compare components of plane normal (normalized vector, so components
        // are in the range [-1, 1]).
        if (plane1.n[0] < plane2.n[0] - epsilon) {
            return -1;
        }
        else if (plane1.n[0] > plane2.n[0] + epsilon) {
            return +1;
        }

        if (plane1.n[1] < plane2.n[1] - epsilon) {
            return -1;
        }
        else if (plane1.n[1] > plane2.n[1] + epsilon) {
            return +1;
        }

        if (plane1.n[2] < plane2.n[2] - epsilon) {
            return -1;
        }
        else if (plane1.n[2] > plane2.n[2] + epsilon) {
            return +1;
        }

        // Compare plane constants
        double tolerance = Math.abs(Math.max(plane1.d, plane2.d) * epsilon);
        if (plane1.d < plane2.d - tolerance) {
            return -1;
        }
        else if (plane1.d > plane2.d + tolerance) {
            return +1;
        }
        return 0;
    }

    /**
    Plane is a reference to one of the shaft planes. Returns true if the plane
    differs from all previous defined planes.
    */
    private boolean uniqueShaftPlane(ShaftPlane parameterPlane, double epsilon) {
        for (int i = 0; planeSet[i] != parameterPlane; i++) {
            if (compareShaftPlanes(planeSet[i], parameterPlane, epsilon) == 0) {
                return false;
            }
        }
        return true;
    }

    /**
    Fills in normal and plane constant
    */
    private static void fillInPlane(ShaftPlane plane, double nx, double ny, double nz, double d) {
        plane.n[0] = nx;
        plane.n[1] = ny;
        plane.n[2] = nz;
        plane.d = d;
    }

    /**
    Construct the planes determining the shaft that use edges of polygon1 and vertices of polygon2.
    */
    private void constructPolygonToPolygonPlanes(ConvexPolygon polygon1, ConvexPolygon polygon2, double epsilon) {
        Vector3Dd normal = new Vector3Dd();
        int localPlaneIndex = (int)numberOfPlanesInSet;
        int maxPlanesPerEdge;

        // Test polygon2 wrt plane of polygon1
        normal = polygon1.normal; // Convert to double precision equivalent
        switch (testPolygonWithRespectToPlane(polygon2, normal, polygon1.planeConstant, epsilon)) {
            case INSIDE:
                // polygon2 is on negative side of plane of polygon1.
                fillInPlane(
                    planeSet[localPlaneIndex],
                    polygon1.normal.x(), polygon1.normal.y(), polygon1.normal.z(), polygon1.planeConstant);
                if (uniqueShaftPlane(planeSet[localPlaneIndex], epsilon)) {
                    localPlaneIndex++;
                }
                maxPlanesPerEdge = 1;
                break;
            case OUTSIDE:
                // polygon2 is on positive side of plane of polygon1; invert normal and constant.
                fillInPlane(
                    planeSet[localPlaneIndex],
                    -polygon1.normal.x(), -polygon1.normal.y(), -polygon1.normal.z(), -polygon1.planeConstant);
                if (uniqueShaftPlane(planeSet[localPlaneIndex], epsilon)) {
                    localPlaneIndex++;
                }
                maxPlanesPerEdge = 1;
                break;
            case OVERLAP:
                // Plane of polygon1 cuts polygon2: up to two shaft planes per edge.
                maxPlanesPerEdge = 2;
                break;
            default:
                // COPLANAR degenerate case
                return;
        }

        for (int i = 0; i < polygon1.numberOfVertices; i++) {
            // For each edge of polygon1
            Vector3Dd current = polygon1.vertex[i];
            Vector3Dd next = polygon1.vertex[(i + 1) % polygon1.numberOfVertices];
            int planesFoundForEdge = 0;

            for (int j = 0; j < polygon2.numberOfVertices && planesFoundForEdge < maxPlanesPerEdge; j++) {
                // For each vertex of polygon2
                Vector3Dd other = polygon2.vertex[j];

                // Compute normal and plane constant of plane formed by current, next and other
                normal = other.subtract(next).crossProduct(current.subtract(next));
                double localNorm = normal.length();
                if (localNorm < epsilon) {
                    continue;
                }
                // Co-linear vertices, try next vertex on polygon2
                normal = normal.multiplyByInverse(localNorm, epsilon);
                double d = -normal.dotProduct(current);

                // Test position of polygon1 with respect to constructed plane.
                ShaftPlanePosition side =
                    testPointWithRespectToPlane(polygon1.vertex[(i + 2) % polygon1.numberOfVertices], normal, d, epsilon);
                for (int k = (i + 3) % polygon1.numberOfVertices; k != i; k = (k + 1) % polygon1.numberOfVertices) {
                    ShaftPlanePosition nSide = testPointWithRespectToPlane(polygon1.vertex[k], normal, d, epsilon);
                    if (side == ShaftPlanePosition.COPLANAR) {
                        side = nSide;
                    }
                    else if (nSide != ShaftPlanePosition.COPLANAR && side != nSide) {
                        // side==INSIDE and nSide==OUTSIDE or vice versa
                        side = ShaftPlanePosition.OVERLAP;
                    }
                }
                if (side != ShaftPlanePosition.INSIDE && side != ShaftPlanePosition.OUTSIDE) {
                    continue; // Not a valid candidate shaft plane
                }

                // Verify whether polygon2 is on the same side of constructed plane.
                if (verifyPolygonWithRespectToPlane(polygon2, normal, d, side, epsilon)) {
                    if (side == ShaftPlanePosition.INSIDE) {
                        // polygon1 and polygon2 are on negative side as it should be
                        fillInPlane(planeSet[localPlaneIndex], normal.x(), normal.y(), normal.z(), d);
                    }
                    else {
                        fillInPlane(planeSet[localPlaneIndex], -normal.x(), -normal.y(), -normal.z(), -d);
                    }
                    if (uniqueShaftPlane(planeSet[localPlaneIndex], epsilon)) {
                        localPlaneIndex++;
                    }
                    planesFoundForEdge++;
                }
            }
        }

        numberOfPlanesInSet = localPlaneIndex;
    }

    /**
    Constructs a shaft enclosing the two given polygons.
    */
    public void constructFromPolygonToPolygon(ConvexPolygon polygon1, ConvexPolygon polygon2, double epsilon) {
        // No reference bounding boxes to test with
        referenceItem1 = null;
        referenceItem2 = null;

        // Shaft extent: bounding box containing the bounding boxes of the polygons
        extentBoundingBox = polygon1.bounds;
        extentBoundingBox = extentBoundingBox.enclosing(polygon2.bounds);

        // Nothing (yet) to omit
        patchIdsToOmit[0] = NONE;
        patchIdsToOmit[1] = NONE;
        geometryIdsToAvoidOpening[0] = NONE;
        geometryIdsToAvoidOpening[1] = NONE;
        numberOfGeometriesToOmit = 0;
        numberOfGeometriesToAvoidOpen = 0;
        cut = false;

        // Center positions of polygons define a line guaranteed to lie inside shaft
        center1 = polygon1.vertex[0];
        for (int i = 1; i < polygon1.numberOfVertices; i++) {
            center1 = center1.add(polygon1.vertex[i]);
        }
        center1 = center1.multiplyByInverse((double)polygon1.numberOfVertices, epsilon);

        center2 = polygon2.vertex[0];
        for (int i = 1; i < polygon2.numberOfVertices; i++) {
            center2 = center2.add(polygon2.vertex[i]);
        }
        center2 = center2.multiplyByInverse((double)polygon2.numberOfVertices, epsilon);

        // Determine shaft planes
        numberOfPlanesInSet = 0;
        constructPolygonToPolygonPlanes(polygon1, polygon2, epsilon);
        constructPolygonToPolygonPlanes(polygon2, polygon1, epsilon);
    }

    /**
    Tests a bounding volume against the shaft: returns INSIDE if inside shaft,
    OVERLAP if it overlaps, OUTSIDE if it is outside shaft.
    */
    private ShaftPlanePosition boundingBoxTest(AxisAlignedBoundingBox parameterBoundingBox, double epsilon) {
        // Test against extent box
        if (parameterBoundingBox.isDisjointFrom(extentBoundingBox)) {
            return ShaftPlanePosition.OUTSIDE;
        }

        // Test against plane set: if nearest corner is on/outside any shaft plane, object is outside
        for (int i = 0; i < numberOfPlanesInSet; i++) {
            ShaftPlane localPlane = planeSet[i];
            if (nearestCornerValue(localPlane, parameterBoundingBox) > -Math.abs(localPlane.d * epsilon)) {
                return ShaftPlanePosition.OUTSIDE;
            }
        }

        // Test against reference bounding boxes
        if ((referenceItem1 != null && !parameterBoundingBox.isDisjointFrom(referenceItem1))
            || (referenceItem2 != null && !parameterBoundingBox.isDisjointFrom(referenceItem2))) {
            return ShaftPlanePosition.OVERLAP;
        }

        // If farthest corner is outside any shaft plane, it overlaps; otherwise inside
        for (int i = 0; i < numberOfPlanesInSet; i++) {
            ShaftPlane localPlane = planeSet[i];
            if (farthestCornerValue(localPlane, parameterBoundingBox) > Math.abs(localPlane.d * epsilon)) {
                return ShaftPlanePosition.OVERLAP;
            }
        }

        return ShaftPlanePosition.INSIDE;
    }

    /**
    Tests a patch against shaft: INSIDE, OVERLAP or OUTSIDE.
    Sets cut=true if full occlusion is detected.
    */
    // Scratch storage reused across shaftPatchTest calls (single threaded
    // rendering core, no recursion; the C++ port keeps these on the stack).
    // Every slot that is read is written first on each call.
    private static final int[] shaftPatchTestScratchInAll = new int[Patch.MAXIMUM_VERTICES_PER_PATCH];
    private static final double[] shaftPatchTestScratchTMin = new double[Patch.MAXIMUM_VERTICES_PER_PATCH];
    private static final double[] shaftPatchTestScratchTMax = new double[Patch.MAXIMUM_VERTICES_PER_PATCH];
    private static final double[] shaftPatchTestScratchPTol = new double[Patch.MAXIMUM_VERTICES_PER_PATCH];
    private static final double[] shaftPatchTestScratchE = new double[Patch.MAXIMUM_VERTICES_PER_PATCH];
    private static final ShaftPlanePosition[] shaftPatchTestScratchSide = new ShaftPlanePosition[Patch.MAXIMUM_VERTICES_PER_PATCH];
    private static final RpkRayHit shaftPatchTestScratchHitStore = new RpkRayHit();
    private static final double[] shaftPatchTestScratchDistance = new double[1];

    private ShaftPlanePosition shaftPatchTest(Patch patch, double epsilon) {
        int[] inAll = shaftPatchTestScratchInAll;
        double[] tMin = shaftPatchTestScratchTMin;
        double[] tMax = shaftPatchTestScratchTMax;
        double[] pTol = shaftPatchTestScratchPTol;
        RpkRayHit hitStore = shaftPatchTestScratchHitStore;

        // Start by assuming all vertices are inside all shaft planes
        boolean someOut = false;
        for (int j = 0; j < patch.getNumberOfVertices(); j++) {
            inAll[j] = 1;
            tMin[j] = 0.0;
            tMax[j] = 1.0;
            pTol[j] = (epsilon) * patch.getVertices()[j].point.manhattanLength();
        }

        for (int i = 0; i < numberOfPlanesInSet; i++) {
            // Test patch against i-th shaft plane
            ShaftPlane localPlane = planeSet[i];
            double[] e = shaftPatchTestScratchE;
            ShaftPlanePosition[] side = shaftPatchTestScratchSide;
            boolean in = false;
            boolean out = false;

            for (int j = 0; j < patch.getNumberOfVertices(); j++) {
                Vector3Dd v = patch.getVertices()[j].point;
                // planeNormal.dotProduct(v) + d in the C++ port, written out to
                // avoid allocating the normal per plane (same operation order)
                e[j] = localPlane.n[0] * v.x() + localPlane.n[1] * v.y() + localPlane.n[2] * v.z() + localPlane.d;
                double tolerance = Math.abs(localPlane.d) * epsilon + pTol[j];
                side[j] = ShaftPlanePosition.COPLANAR;
                if (e[j] > tolerance) {
                    side[j] = ShaftPlanePosition.OUTSIDE;
                    out = true;
                }
                else if (e[j] < -tolerance) {
                    side[j] = ShaftPlanePosition.INSIDE;
                    in = true;
                }
                if (side[j] != ShaftPlanePosition.INSIDE) {
                    inAll[j] = 0;
                }
            }

            if (!in) {
                // Patch contains no vertices on inside side of plane
                return ShaftPlanePosition.OUTSIDE;
            }

            if (out) {
                // At least one vertex inside and one outside this plane
                someOut = true;

                for (int j = 0; j < patch.getNumberOfVertices(); j++) {
                    // Reduce segment of edge that can lie within shaft
                    int k = (j + 1) % patch.getNumberOfVertices();
                    if (side[j] != side[k]) {
                        if (side[k] == ShaftPlanePosition.OUTSIDE) {
                            // Decrease tMax[j]
                            if (side[j] == ShaftPlanePosition.INSIDE) {
                                if (tMax[j] > tMin[j]) {
                                    double t = e[j] / (e[j] - e[k]);
                                    if (t < tMax[j]) {
                                        tMax[j] = t;
                                    }
                                }
                            }
                            else {
                                // side[j] == COPLANAR, whole edge lies outside
                                tMax[j] = -epsilon;
                            }
                        }
                        else if (side[j] == ShaftPlanePosition.OUTSIDE) {
                            // Increase tMin[j]
                            if (side[k] == ShaftPlanePosition.INSIDE) {
                                if (tMin[j] < tMax[j]) {
                                    double t = e[j] / (e[j] - e[k]);
                                    if (t > tMin[j]) {
                                        tMin[j] = t;
                                    }
                                }
                            }
                            else {
                                // side[k] == COPLANAR, whole edge lies outside
                                tMin[j] = 1.0 + epsilon;
                            }
                        }
                    }
                    else if (side[j] == ShaftPlanePosition.OUTSIDE) {
                        // Whole edge lies outside
                        tMax[j] = -epsilon;
                    }
                }
            }
        }

        // Remaining tests only work if shaft planes alone determine shaft
        if (referenceItem1 != null || referenceItem2 != null) {
            return ShaftPlanePosition.OVERLAP;
        }

        if (!someOut) {
            // No patch vertices are outside shaft
            return ShaftPlanePosition.INSIDE;
        }

        for (int j = 0; j < patch.getNumberOfVertices(); j++) {
            if (inAll[j] != 0) {
                // At least one patch vertex is really inside shaft
                return ShaftPlanePosition.OVERLAP;
            }
        }

        // All vertices are outside or on shaft. Check whether edges intersect shaft
        for (int j = 0; j < patch.getNumberOfVertices(); j++) {
            if (tMin[j] + epsilon < tMax[j] - epsilon) {
                return ShaftPlanePosition.OVERLAP;
            }
        }

        // All vertices and edges are outside shaft. Either patch is fully outside,
        // or it cuts the shaft.
        final Ray ray = Ray.fromAffine(center1, center2.subtract(center1));
        double[] dist = shaftPatchTestScratchDistance;
        dist[0] = 1.0 - epsilon;
        if (patch.intersect(
            ray,
            epsilon,
            dist,
            RayHitFlag.FRONT | RayHitFlag.BACK,
            hitStore,
            NO_EXCLUSIONS) != null) {
            cut = true;
            return ShaftPlanePosition.OVERLAP;
        }

        return ShaftPlanePosition.OUTSIDE;
    }

    /**
    Returns true if the patch id is to be omitted during shaft culling.
    */
    private boolean patchIsOnOmitSet(int id) {
        for (int i = 0; i < numberOfGeometriesToOmit && i < MAX_SKIP_ELEMENTS; i++) {
            if (patchIdsToOmit[i] == id) {
                return true;
            }
        }
        return false;
    }

    /**
    Returns true if geometry is not to be opened during shaft culling.
    */
    private boolean closedGeometry(RpkGeometry geometry) {
        for (int i = 0; i < numberOfGeometriesToAvoidOpen && i < MAX_SKIP_ELEMENTS; i++) {
            if (geometryIdsToAvoidOpening[i] == geometry.id) {
                return true;
            }
        }
        return false;
    }

    /**
    Given a patch list, checks every patch and returns a culled list
    containing inside or overlapping patches.
    */
    private void cullPatches(ArrayList<Patch> patchList, ArrayList<Patch> culledPatchList, double epsilon) {
        culledPatchList.clear();
        for (int i = 0; patchList != null && i < patchList.size() && !cut; i++) {
            Patch patch = patchList.get(i);
            if (patchIsOnOmitSet(patch.getId())) {
                continue;
            }

            ShaftPlanePosition boundingBoxSide = boundingBoxTest(faceBounds.get(patch.getFaceIndex()), epsilon);
            // Patch bounding box is inside the shaft, or overlaps with it. If it
            // overlaps, do a more expensive, but definitive, test to see whether
            // the patch itself is inside, outside or overlapping the shaft
            if (boundingBoxSide != ShaftPlanePosition.OUTSIDE
                && (boundingBoxSide == ShaftPlanePosition.INSIDE
                    || shaftPatchTest(patch, epsilon) != ShaftPlanePosition.OUTSIDE)) {
                culledPatchList.add(patch);
            }
        }
    }

    /**
    Adds geometry to candidate list, duplicating if it was created during previous shaft culling.
    */
    private void keep(RpkGeometry geometry, ArrayList<RpkGeometry> candidateList, double epsilon) {
        if (geometry.shaftCullGeometry && geometry.className == GeometryClassId.PATCH_SET) {
            PatchSet oldPatchSet = (PatchSet)geometry;
            RpkGeometry newGeometry = createPatchSetWithPool(oldPatchSet.getPatchList(), epsilon);
            newGeometry.shaftCullGeometry = true;
            newGeometry.isDuplicate = true;
            candidateList.add(newGeometry);
        }
        else {
            candidateList.add(geometry);
        }
    }

    /**
    Breaks geometry into components and does shaft culling on components.
    */
    private void shaftCullOpen(RpkGeometry geometry, ArrayList<RpkGeometry> candidateList, ShaftCullStrategy strategy, double epsilon) {
        if (geometry.isCompound()) {
            Compound compound = (Compound)geometry;
            doCulling(compound.children, candidateList, strategy, epsilon);
        }
        else {
            ArrayList<Patch> geometryPatchesList = RpkGeometry.patchListReference(geometry);
            ArrayList<Patch> culledPatches = new ArrayList<>();
            cullPatches(geometryPatchesList, culledPatches, epsilon);

            if (culledPatches.size() > 0) {
                PatchSet newGeometry = createPatchSetWithPool(culledPatches, epsilon);
                newGeometry.shaftCullGeometry = true;
                newGeometry.isDuplicate = false;
                candidateList.add(newGeometry);
            }
            culledPatches.clear();
        }
    }

    /**
    Tests geometry with respect to shaft. If inside or overlapping, it is either
    copied as-is or opened depending on shaft culling strategy.
    */
    public void cullGeometry(RpkGeometry geometry, ArrayList<RpkGeometry> candidateList, ShaftCullStrategy strategy, double epsilon) {
        // The omit set holds patch ids and is honoured for patches by cullPatches;
        // reading a patch id from a geometry (the former C++ reinterpret_cast) was
        // undefined behaviour
        // Unbounded geoms always overlap the shaft
        ShaftPlanePosition side = geometry.bounded ? boundingBoxTest(geometry.boundingBox, epsilon) : ShaftPlanePosition.OVERLAP;
        switch (side) {
            case INSIDE:
                if (strategy == ShaftCullStrategy.ALWAYS_OPEN && !closedGeometry(geometry)) {
                    shaftCullOpen(geometry, candidateList, strategy, epsilon);
                }
                else {
                    keep(geometry, candidateList, epsilon);
                }
                break;
            case OVERLAP:
                if (closedGeometry(geometry)) {
                    keep(geometry, candidateList, epsilon);
                }
                else {
                    shaftCullOpen(geometry, candidateList, strategy, epsilon);
                }
                break;
            default:
                break;
        }
    }

    /**
    Adds all objects from world that overlap or lie inside the shaft to candidate list.
    */
    public void doCulling(ArrayList<RpkGeometry> world, ArrayList<RpkGeometry> candidateList, ShaftCullStrategy strategy, double epsilon) {
        for (int i = 0; world != null && i < world.size() && !cut; i++) {
            cullGeometry(world.get(i), candidateList, strategy, epsilon);
        }
    }
}
