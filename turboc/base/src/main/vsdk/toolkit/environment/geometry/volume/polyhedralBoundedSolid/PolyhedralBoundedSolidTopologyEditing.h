#ifndef __PBS_TOPOLOGY_EDITING__
#define __PBS_TOPOLOGY_EDITING__

#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidNumericPolicy.h"
class PolyhedralBoundedSolid;
class _PolyhedralBoundedSolidFace;

/**
Contains topology-editing operations for `PolyhedralBoundedSolid` that are
built on Euler operators.
*/
class PolyhedralBoundedSolidTopologyEditing {
public:
    /**
    After section [MANT1988].12.4.2 and program [MANT1988].12.9.
    @param solidRef target solid instance
    @param faceId face id to glue
    */
    /// BORROW: `solidRef`: solid of the caller, read or edited in place; never deleted here.
    static void loopGlue(PolyhedralBoundedSolid* solidRef, int faceId);

    /**
    Glues two coincident loops from a face by applying Euler operators.
    @param solidRef target solid instance
    @param faceRef face containing at least two loops to glue
    */
    /// BORROW: `solidRef`: solid of the caller, read or edited in place; never deleted here.
    /// BORROW: `faceRef`: valid during the call; never deleted here.
    static void loopGlue(PolyhedralBoundedSolid* solidRef, _PolyhedralBoundedSolidFace* faceRef);

    /**
    Modifies ids for current solid's vertices, edges, faces and half-edges to
    make them consecutive from 1.
    @param solidRef target solid instance
    */
    /// BORROW: `solidRef`: valid during the call; never deleted here.
    static void compactIds(PolyhedralBoundedSolid* solidRef);

    /**
    Removes all "inessential" edges of current solid (i.e. edges that
    separates two coplanar faces, or that occurs just in a single face).
    This is an answer to problem [MANT1988].15.2, needed by the maximal
    faces requirement of section [MANT1988].15.5.
    @param solidRef target solid instance
    */
    /// BORROW: `solidRef`: solid of the caller, read or edited in place; never deleted here.
    static void maximizeFaces(PolyhedralBoundedSolid* solidRef);

    /**
    Removes edges whose two endpoints are geometrically coincident, merging
    the two vertices into one via `lkev`, as the pre-processing step of
    [MANT1988].15 before `setOpGenerate`.
    @param solidRef target solid instance
    @param context tolerance context used to detect coincidence
    @return number of edges collapsed
    */
    /// BORROW: `solidRef`: valid during the call; never deleted here.
    static int weldCoincidentVertices(PolyhedralBoundedSolid* solidRef,
        const PolyhedralBoundedSolidNumericPolicy::ToleranceContext& context);

private:
    PolyhedralBoundedSolidTopologyEditing();
};

#endif
