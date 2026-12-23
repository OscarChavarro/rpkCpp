#ifndef __PATCH_FRAME__
#define __PATCH_FRAME__

#include "vsdk/toolkit/common/linealAlgebra/Vector2Dd.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/element/PlanarFace.h"

/**
Orthonormal 2D frame of the plane of a patch: origin at vertex 0, x axis
along edge 0, y axis = normal x x axis. Lengths and angles in the frame are
the ones in space, so the 2D computations of the discontinuity meshing
(splitting, point location, Delaunay quality) are metric, which the (u, v)
parameters of a quadrilateral are not. The vertices of a patch, counter
clockwise around its normal, are counter clockwise in the frame.
Immutable.
*/
class PatchFrame {
  private:
    Vector3Dd origin;
    Vector3Dd xAxis;
    Vector3Dd yAxis;
    Vector3Dd normal;

  public:
    PatchFrame();
    explicit PatchFrame(const PlanarFace &face);

    /** Coordinates in the frame of the orthogonal projection of a point on the plane */
    Vector2Dd toPlane(const Vector3Dd &point) const;

    /** Point in space of the frame coordinates */
    Vector3Dd toSpace(const Vector2Dd &point) const;

    const Vector3Dd &getOrigin() const;
    const Vector3Dd &getXAxis() const;
    const Vector3Dd &getYAxis() const;
    const Vector3Dd &getNormal() const;
};

#endif
