// Copyright (c) 2004-2006  INRIA Sophia-Antipolis (France).
// All rights reserved.
//
// This file is part of CGAL (www.cgal.org).
//
// $URL$
// $Id$
// SPDX-License-Identifier: GPL-3.0-or-later OR LicenseRef-Commercial
//
//
// Author(s)     : Laurent RINEAU

// References:
// [LAWS1977] Lawson, C. L. "Software for C1 Surface Interpolation". JPL
//     Publication 77-30, 1977. Also in Mathematical Software III, Academic
//     Press, 1977, pp. 161-194.
// [GUIB1985] Guibas, L. and Stolfi, J. "Primitives for the Manipulation of
//     General Subdivisions and the Computation of Voronoi Diagrams". ACM
//     Transactions on Graphics 4(2), 1985, pp. 74-123.

#ifndef CGAL_CIRCLE_TEST_CRITERION_H
#define CGAL_CIRCLE_TEST_CRITERION_H

#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/planar/_PlanarPredicates.h"

/**
 * Criterion that says whether an edge has to be split to make the triangulation Delaunay. The
 * articles about refinement only use "encroached" for the edges of `_DiametralCircleCriterion`.
 * Here it is also used for the edges that are not strictly locally conforming Delaunay.
 *
 * An edge that is not encroached passes the circle test of definition 8.2 of section [GUIB1985].8:
 * the vertex at one of its sides is not inside of the circle of the triangle at the other one. When
 * all the edges pass it, constrained or not, the triangulation is Delaunay (lemma 8.4 of that
 * section, and theorem [LAWS1977].3.2.1.2).
 *
 * As opposed to the test of the article, an edge is encroached when its four points are on the same
 * circle.
 *
 * \param Tr The type of the triangulation.
 */
template <typename Tr>
struct _CircleTestCriterion
{
  typedef typename Tr::VertexHandle VertexHandle;
  typedef typename Tr::FaceHandle FaceHandle;
  typedef typename Tr::Point Point;

  /** Whether the edge (`fh`, `i`) is encroached. */
  bool isEncroached(const Tr& tr,
                    const FaceHandle& fh,
                    const int i) const
  {
    VertexHandle vi;
    VertexHandle mvi;

    if(findOppositeVertices(tr, fh, i, vi, mvi)) {
      return false;
    }

    const VertexHandle& va = fh->vertex(tr. cw(i));
    const VertexHandle& vb = fh->vertex(tr.ccw(i));

    return !isOutsideOfCircle(vi, vb, va, mvi);
  }

  /** The same test for the edge (`va`, `vb`). */
  bool isEncroached(const Tr& tr,
                    const VertexHandle& va,
                    const VertexHandle& vb) const
  {
    FaceHandle fh;
    int i = 0;
      tr.isEdge(va, vb, fh, i);

    VertexHandle vi;
    VertexHandle mvi;

    if(findOppositeVertices(tr, fh, i, vi, mvi)) {
      return false;
    }

    return !isOutsideOfCircle(vi, vb, va, mvi);
  }

private:
  /** Private function that computes the two vertex vi and mvi that are
      one each side of the edge (fh, i) (vi is in fh and mvi is in
      fh->neighbor(i)) and return true if one of them is infinite.
  */
  bool
  findOppositeVertices(const Tr& tr,
                       const FaceHandle& fh,
                       const int i,
                       VertexHandle& vi,
                       VertexHandle& mvi) const
  {
    vi = fh->vertex(i);
    mvi = tr.tds().mirrorVertex(fh, i);

    return ( tr.isInfinite(vi) || tr.isInfinite(mvi) );
  }

  /** Private function that returns true if the vertex vs is outside the
      oriented circle passing through vp, vq and vr.
  */
  bool
  isOutsideOfCircle(const VertexHandle& vp,
                    const VertexHandle& vq,
                    const VertexHandle& vr,
                    const VertexHandle& vs) const
  {
    const Point& p = vp->point();
    const Point& q = vq->point();
    const Point& r = vr->point();
    const Point& s = vs->point();

    // The circle criterion of section [LAWS1977].3.1.2 is the InCircle test of section
    // [GUIB1985].8, with the determinant of its lemma 8.1.
    return ( _PlanarPredicates::sideOfOrientedCircle(p, q, r, s) < 0 );
  }
}; // end of struct _CircleTestCriterion

#endif // CGAL_CIRCLE_TEST_CRITERION_H
