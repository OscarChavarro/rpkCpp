#ifndef PLANAR_TRIANGLE_H
#define PLANAR_TRIANGLE_H

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector2Dd.h"

// Triangle of the plane, with its three corners in order.
class _PlanarTriangle {
private:
    Vector2Dd corners[3];

public:
    _PlanarTriangle(const Vector2Dd& p, const Vector2Dd& q, const Vector2Dd& r);

    // The orientation matters, but not the corner the triangle starts with.
    BOOLEAN equals(const _PlanarTriangle& other) const;

    /// BORROW (return): array `corners`; never deleted by the caller.
    const Vector2Dd *getCorners() const { return corners; }
};

#endif
