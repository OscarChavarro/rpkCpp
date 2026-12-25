#ifndef __POINT_FORM_FACTOR__
#define __POINT_FORM_FACTOR__

#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"

/**
Analytic, unoccluded form factor from a point with a normal to a triangle
that emits from its front side (Lambert's contour integral,
F = 1 / (2 pi) sum over the edges of beta_i n . (R_i x R_i+1) / |R_i x R_i+1|).
The part of the triangle behind the tangent plane of the point is clipped
away first. Stateless.
*/
class PointFormFactor {
  private:
    static const int MAXIMUM_VERTICES = 4;

  public:
    /**
    @param point the receiving point
    @param normal its unit normal
    @param verticesRef the triangle
    @param sourceNormal the unit normal of the triangle, the side it emits to
    */
    /// BORROW: `verticesRef`: valid during the call; never deleted here.
    static double toTriangle(
        const Vector3Dd &point,
        const Vector3Dd &normal,
        const Vector3Dd verticesRef[3],
        const Vector3Dd &sourceNormal);
};

#endif
