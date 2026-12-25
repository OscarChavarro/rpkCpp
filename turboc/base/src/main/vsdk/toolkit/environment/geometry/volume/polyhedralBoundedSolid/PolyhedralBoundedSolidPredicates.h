#ifndef __PLYHDRL_BNDD_SLD_PRDCTS__
#define __PLYHDRL_BNDD_SLD_PRDCTS__

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidNumericPolicy.h"
class PolyhedralBoundedSolid;

class PolyhedralBoundedSolidPredicates {
public:
    /// BORROW: `solidRef`: valid during the call; never deleted here.
    static BOOLEAN isPointInside(
        PolyhedralBoundedSolid* solidRef,
        const Vector3Dd& point);

    /**
    Classifies a point against the solid, as `Geometry::doContainmentTest`:
    `LIMIT` if it lies on a face (closer than the tolerance to the plane of
    the face, and inside the face polygon with that tolerance), otherwise
    `INSIDE` or `OUTSIDE` as decided by the robust `isPointInside`.

    @param solidRef the solid to test against (object-space geometry)
    @param point the query point, in the solid's object space
    @param distanceTolerance distance to the boundary under which the point
    is classified as `LIMIT` (the numeric tolerance of the solid is used if
    it is larger)
    @return Geometry::INSIDE, Geometry::OUTSIDE or Geometry::LIMIT
    */
    /// BORROW: `solidRef`: valid during the call; never deleted here.
    static int classifyPoint(
        PolyhedralBoundedSolid* solidRef,
        const Vector3Dd& point,
        double distanceTolerance);

    /// BORROW: `solidRef`: valid during the call; never deleted here.
    static int quantitativeInvisibility(
        PolyhedralBoundedSolid* solidRef,
        const Vector3Dd& eye,
        const Vector3Dd& point);

private:
    enum {
        OUTSIDE = 0,
        INTERIOR = 1,
        ON_SURFACE = 2
    };

    /// BORROW: `solidRef`: valid during the call; never deleted here.
    static int classifyOnSegment(
        PolyhedralBoundedSolid* solidRef,
        const Vector3Dd& from,
        const Vector3Dd& to,
        const PolyhedralBoundedSolidNumericPolicy::ToleranceContext& context);
};

#endif
