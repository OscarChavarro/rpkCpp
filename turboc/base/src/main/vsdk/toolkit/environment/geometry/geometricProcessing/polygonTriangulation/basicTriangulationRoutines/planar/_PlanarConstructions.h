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

#ifndef PLANAR_CONSTRUCTIONS_H
#define PLANAR_CONSTRUCTIONS_H

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector2Dd.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/planar/_PlanarLine.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/planar/_PlanarSegment.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/planar/_PlanarTriangle.h"

// Measures and new points. They are evaluated in double precision and their
// rounding errors are part of the result of the triangulations: the order of
// the operations matters.
class _PlanarConstructions {
public:
    // Difference of the products of the diagonals of the matrix (ux uy; vx vy).
    static double determinant(double ux, double uy, double vx, double vy);

    static double dotProduct(const Vector2Dd& u, const Vector2Dd& v);

    // Positive for counterclockwise triangles.
    static double signedArea(const Vector2Dd& p, const Vector2Dd& q, const Vector2Dd& r);

    static double squaredDistance(const Vector2Dd& p, const Vector2Dd& q);
    static double squaredDistance(const Vector2Dd& point, const _PlanarLine& line);
    static double squaredDistance(const Vector2Dd& point, const _PlanarSegment& segment);

    static Vector2Dd midpoint(const Vector2Dd& p, const Vector2Dd& q);
    static Vector2Dd centroid(const Vector2Dd& p, const Vector2Dd& q, const Vector2Dd& r);
    static Vector2Dd circumcenter(const Vector2Dd& p, const Vector2Dd& q, const Vector2Dd& r);

    // Returns false, without changing the point, when there is not a single
    // point in common or it is too far to be represented.
    static BOOLEAN intersect(const _PlanarLine& line, const _PlanarLine& other, Vector2Dd& point);

    // Returns false, without changing the point, when there is not a single
    // point in common. The answer is exact; the point is rounded.
    static BOOLEAN intersect(const _PlanarSegment& segment, const _PlanarSegment& other,
        Vector2Dd& point);

    // Point in common of two segments that cross each other. Each coordinate is
    // the double precision number closest to the exact one. It is much slower
    // than the other functions.
    static Vector2Dd closestToCrossing(const _PlanarSegment& segment, const _PlanarSegment& other);
};

#endif
