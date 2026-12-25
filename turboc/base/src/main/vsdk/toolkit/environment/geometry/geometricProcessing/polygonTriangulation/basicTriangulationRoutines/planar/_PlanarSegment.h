#ifndef PLANAR_SEGMENT_H
#define PLANAR_SEGMENT_H

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector2Dd.h"

// Segment of the plane, oriented from its source to its target.
class _PlanarSegment {
private:
    Vector2Dd source;
    Vector2Dd target;

public:
    _PlanarSegment(const Vector2Dd& sourcePoint, const Vector2Dd& targetPoint);

    // The orientation matters.
    BOOLEAN equals(const _PlanarSegment& other) const;

    const Vector2Dd &getSource() const { return source; }
    const Vector2Dd &getTarget() const { return target; }
};

#endif
