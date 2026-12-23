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

#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/encroachedSegments/_EncroachedSubsegmentsLevelBase.h"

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
 */
class _CircleTestCriterion : public _EncroachmentCriterion
{
public:
  /** Whether the edge (`fh`, `i`) is encroached. */
  virtual BOOLEAN isEncroached(const _ConstrainedMesh& tr,
                               const FaceHandle& fh,
                               const int i) const;

  /** The same test for the edge (`va`, `vb`). */
  virtual BOOLEAN isEncroached(const _ConstrainedMesh& tr,
                               const VertexHandle& va,
                               const VertexHandle& vb) const;

private:
  /** Private function that computes the two vertex vi and mvi that are
      one each side of the edge (fh, i) (vi is in fh and mvi is in
      fh->neighbor(i)) and return true if one of them is infinite.
  */
  BOOLEAN
  findOppositeVertices(const _ConstrainedMesh& tr,
                       const FaceHandle& fh,
                       const int i,
                       VertexHandle& vi,
                       VertexHandle& mvi) const;

  /** Private function that returns true if the vertex vs is outside the
      oriented circle passing through vp, vq and vr.
  */
  BOOLEAN
  isOutsideOfCircle(const VertexHandle& vp,
                    const VertexHandle& vq,
                    const VertexHandle& vr,
                    const VertexHandle& vs) const;
};

#endif // CGAL_CIRCLE_TEST_CRITERION_H
