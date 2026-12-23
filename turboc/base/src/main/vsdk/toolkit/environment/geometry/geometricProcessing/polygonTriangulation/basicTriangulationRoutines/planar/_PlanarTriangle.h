#ifndef PLANAR_TRIANGLE_H
#define PLANAR_TRIANGLE_H

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector2Dd.h"

// Triangle of the plane, with its three corners in order.
class _PlanarTriangle {
public:
    Vector2Dd corners[3];

    _PlanarTriangle(const Vector2Dd& p, const Vector2Dd& q, const Vector2Dd& r);

    // The orientation matters, but not the corner the triangle starts with.
    BOOLEAN equals(const _PlanarTriangle& other) const;
};

#endif
