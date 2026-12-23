// Copyright (c) 2000-2004
// Utrecht University (The Netherlands),
// ETH Zurich (Switzerland),
// INRIA Sophia-Antipolis (France),
// Max-Planck-Institute Saarbruecken (Germany),
// and Tel-Aviv University (Israel).  All rights reserved.
//
// This file is based on the 2D kernel of CGAL (www.cgal.org)
//
// SPDX-License-Identifier: LGPL-3.0-or-later
//
// Author(s) of the original code: Herve Bronnimann, Andreas Fabri,
// Geert-Jan Giezeman, Sylvain Pion, Stefan Schirra, Sven Schoenherr

#ifndef PLANAR_PREDICATES_H
#define PLANAR_PREDICATES_H

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector2Dd.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/planar/_PlanarBox.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/planar/_PlanarSegment.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/planar/_PlanarTriangle.h"

// Exact predicates for points with finite coordinates: the answer is the sign
// of an expression as if it had been evaluated without rounding errors. Signs
// are returned as -1, 0 or 1.
class _PlanarPredicates {
public:
    static int compareX(const Vector2Dd& p, const Vector2Dd& q);
    static int compareY(const Vector2Dd& p, const Vector2Dd& q);

    // Lexicographic order: first x, then y.
    static int compareXY(const Vector2Dd& p, const Vector2Dd& q);

    // Positive when p, q, r turn counterclockwise, 0 when they are collinear.
    static int orientation(const Vector2Dd& p, const Vector2Dd& q, const Vector2Dd& r);

    // Positive when t is inside of the circle through p, q, r, for
    // counterclockwise p, q, r. The sign is the opposite for clockwise ones.
    static int sideOfOrientedCircle(const Vector2Dd& p, const Vector2Dd& q,
        const Vector2Dd& r, const Vector2Dd& t);

    // Angle p, q, r with its apex at q: -1 when it is obtuse, 0 when it is
    // right and 1 when it is acute.
    static int angle(const Vector2Dd& p, const Vector2Dd& q, const Vector2Dd& r);

    // Negative when q is closer to p than r.
    static int compareDistance(const Vector2Dd& p, const Vector2Dd& q, const Vector2Dd& r);

    // Positive when the circumcenter of a counterclockwise triangle is to the
    // left of the line that supports the segment.
    static int sideOfCircumcenter(const _PlanarSegment& segment, const _PlanarTriangle& triangle);

    // Whether the segment and the box have some point in common.
    static BOOLEAN intersects(const _PlanarBox& box, const _PlanarSegment& segment);
};

#endif
