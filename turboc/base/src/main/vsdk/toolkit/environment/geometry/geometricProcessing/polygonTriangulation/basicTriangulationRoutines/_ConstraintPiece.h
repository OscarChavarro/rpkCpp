#ifndef CONSTRAINT_PIECE_H
#define CONSTRAINT_PIECE_H

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector2Dd.h"

// Part of a constraint segment between two consecutive vertices of the arrangement of the
// polygon and its constraints, inside of the polygon or on its boundary.
class _ConstraintPiece {
private:
    Vector2Dd start;
    Vector2Dd end;
    int segment;
    BOOLEAN onBoundary;

public:
    // Only used by ArrayList
    _ConstraintPiece() : start(), end(), segment(-1), onBoundary(FALSE) {}

    _ConstraintPiece(const Vector2Dd& startPoint, const Vector2Dd& endPoint, int segmentIndex,
        BOOLEAN isOnBoundary)
        : start(startPoint)
        , end(endPoint)
        , segment(segmentIndex)
        , onBoundary(isOnBoundary)
    {
    }

    const Vector2Dd& getStart() const { return start; }
    const Vector2Dd& getEnd() const { return end; }

    // The lowest of the segments that cover it.
    int getSegment() const { return segment; }

    BOOLEAN isOnBoundary() const { return onBoundary; }
};

#endif
