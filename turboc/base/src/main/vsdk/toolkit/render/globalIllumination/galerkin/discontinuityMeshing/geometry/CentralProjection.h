#ifndef __CENTRAL_PROJECTION__
#define __CENTRAL_PROJECTION__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"

/**
The 3D operations of the discontinuity location: clipping a convex polygon
by a half space, and the central projection of a point onto a plane
([ATHE1978]): from a source vertex through an occluder point (VE events,
shadow of the occluder), or from a source point through an occluder vertex
(EV events). A plane is n . p + c = 0, with signed distance n . p + c.
Stateless.
*/
class CentralProjection {
  public:
    /** Keeps the part of the convex polygon where n . p + c >= minimumDistance */
    /// BORROW: `clippedRef`: valid during the call; never deleted here.
    static void clipByPlane(
        const ArrayList<Vector3Dd> &polygon,
        const Vector3Dd &normal,
        double constant,
        double minimumDistance,
        ArrayList<Vector3Dd> *clippedRef);

    /**
    The point where the line from center through point meets the plane;
    center must be farther from the plane than point, on the same side
    */
    static Vector3Dd project(
        const Vector3Dd &center,
        const Vector3Dd &point,
        const Vector3Dd &normal,
        double constant);
};

#endif
