#ifndef __PBS_GMTRC_VLDTR__
#define __PBS_GMTRC_VLDTR__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidNumericPolicy.h"
class PolyhedralBoundedSolid;
class _PolyhedralBoundedSolidFace;
class Vector3Dd;

/**
Geometric validation helpers for polyhedral B-Reps, centered on the planar
face model of [MANT1988].10.2.1 and the geometric primitives developed in
chapter [MANT1988].13.

The `msg` parameters play the role of the Java `StringBuilder`: failure
details are appended to them, and they can be null when not needed.
*/
class PolyhedralBoundedSolidGeometricValidator {
public:
    /**
    Checks whether a set of face vertices can define the planar polygon
    required by [MANT1988].10.2.1 and by the face-equation procedure of
    [MANT1988].13.1.
    @param points face points
    @return true when the points are coplanar
    */
    static BOOLEAN validateFacePointsAreCoplanar(ArrayList<Vector3Dd>& points);
    static BOOLEAN validateFacePointsAreCoplanar(ArrayList<Vector3Dd>& points, const PolyhedralBoundedSolidNumericPolicy::ToleranceContext& numericContext);

    /**
    Appends the vertex positions of every loop of `faceRef` to `outPoints`.
    @param faceRef face to traverse
    @param outPoints receives the points
    @return false when some loop is empty or not closed (Java returns null)
    */
    /// BORROW: `faceRef`: valid during the call; never deleted here.
    static BOOLEAN extractPointsFromFace(_PolyhedralBoundedSolidFace* faceRef, ArrayList<Vector3Dd>& outPoints);

    /// BORROW: `faceRef`: valid during the call; never deleted here.
    static BOOLEAN validateFaceIsPlanar(_PolyhedralBoundedSolidFace* faceRef);
    /// BORROW: `faceRef`: valid during the call; never deleted here.
    static BOOLEAN validateFaceIsPlanar(_PolyhedralBoundedSolidFace* faceRef, const PolyhedralBoundedSolidNumericPolicy::ToleranceContext& numericContext);

    /// BORROW: `solidRef`, `msgRef`: valid during the call; never deleted here.
    static BOOLEAN validateAllFacesPlanarityAndPlanes(PolyhedralBoundedSolid* solidRef, String* msgRef);
    /// BORROW: `solidRef`, `msgRef`: valid during the call; never deleted here.
    static BOOLEAN validateAllFacesPlanarityAndPlanes(PolyhedralBoundedSolid* solidRef, const PolyhedralBoundedSolidNumericPolicy::ToleranceContext& numericContext, String* msgRef);
    /**
    @param acceptingFacesWithoutArea true to let a face whose area is below
    collapsedFaceAreaThreshold go without a plane: the faces of wires and of
    isolated vertices, which go and come back along their edges
    */
    /// BORROW: `solidRef`, `msgRef`: valid during the call; never deleted here.
    static BOOLEAN validateAllFacesPlanarityAndPlanes(PolyhedralBoundedSolid* solidRef, const PolyhedralBoundedSolidNumericPolicy::ToleranceContext& numericContext, BOOLEAN acceptingFacesWithoutArea, String* msgRef);

    /// BORROW: `solidRef`, `msgRef`: valid during the call; never deleted here.
    static BOOLEAN validateConsistentFaceOrientations(PolyhedralBoundedSolid* solidRef, String* msgRef);
    /// BORROW: `solidRef`, `msgRef`: valid during the call; never deleted here.
    static BOOLEAN validateConsistentFaceOrientations(PolyhedralBoundedSolid* solidRef, const PolyhedralBoundedSolidNumericPolicy::ToleranceContext& numericContext, String* msgRef);

    /// BORROW: `solidRef`, `msgRef`: valid during the call; never deleted here.
    static BOOLEAN validateLoopsStrict(PolyhedralBoundedSolid* solidRef, String* msgRef);
    /// BORROW: `solidRef`, `msgRef`: valid during the call; never deleted here.
    static BOOLEAN validateLoopsStrict(PolyhedralBoundedSolid* solidRef, const PolyhedralBoundedSolidNumericPolicy::ToleranceContext& numericContext, String* msgRef);

    /// BORROW: `solidRef`, `msgRef`: valid during the call; never deleted here.
    static BOOLEAN validateFaceIntersectionsStrict(PolyhedralBoundedSolid* solidRef, String* msgRef);
    /// BORROW: `solidRef`, `msgRef`: valid during the call; never deleted here.
    static BOOLEAN validateFaceIntersectionsStrict(PolyhedralBoundedSolid* solidRef, const PolyhedralBoundedSolidNumericPolicy::ToleranceContext& numericContext, String* msgRef);

    /**
    Area below which a face is collapsed: VSDK.EPSILON scaled by the square
    of the model scale, so that it equals EPSILON for models of unit size
    and is invariant under a uniform change of units.
    */
    static double collapsedFaceAreaThreshold(const PolyhedralBoundedSolidNumericPolicy::ToleranceContext& numericContext);

    /**
    Area of a face: half the length of the Newell vector summed over all
    its loops, so inner loops (holes, oriented the other way) are
    subtracted.
    */
    /// BORROW: `faceRef`: valid during the call; never deleted here.
    static double faceArea(_PolyhedralBoundedSolidFace* faceRef);

    /**
    Rejects collapsed laminae. A lamina is a shell made of exactly two
    faces (which then share all their edges, back to back); it has zero
    volume and is a valid result. It is collapsed when its area is below
    collapsedFaceAreaThreshold. Small faces of shells that enclose volume
    (slivers of a tessellation) are not judged by this rule.
    */
    /// BORROW: `solidRef`, `msgRef`: valid during the call; never deleted here.
    static BOOLEAN validateNoCollapsedLaminae(PolyhedralBoundedSolid* solidRef, const PolyhedralBoundedSolidNumericPolicy::ToleranceContext& numericContext, String* msgRef);

    /**
    Checks that no two distinct vertices of `solidRef` are geometrically
    coincident (distance under `context.bigEpsilon()`).
    @param solidRef solid to inspect
    @param context tolerance context
    @param msgRef collects one line per coincident pair found
    @return true when no coincident vertices are found
    */
    /// BORROW: `solidRef`, `msgRef`: valid during the call; never deleted here.
    static BOOLEAN validateNoCoincidentVertices(PolyhedralBoundedSolid* solidRef, const PolyhedralBoundedSolidNumericPolicy::ToleranceContext& context, String* msgRef);

    /**
    Checks that face and vertex ids are unique and covered by the stored
    maxima of the solid.
    @param solidRef solid to inspect
    @param msgRef collects one line per violation found
    @return true when ids are consistent
    */
    /// BORROW: `solidRef`, `msgRef`: valid during the call; never deleted here.
    static BOOLEAN validateUniqueFaceAndVertexIds(PolyhedralBoundedSolid* solidRef, String* msgRef);
};

#endif
