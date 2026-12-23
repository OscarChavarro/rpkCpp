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

#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/planar/_PlanarPredicates.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/conforming/_CircleTestCriterion.h"

BOOLEAN
_CircleTestCriterion::
isEncroached(const _ConstrainedMesh& tr,
             const FaceHandle& fh,
             const int i) const
{
  VertexHandle vi = NULL;
  VertexHandle mvi = NULL;

  if(findOppositeVertices(tr, fh, i, vi, mvi)) {
    return FALSE;
  }

  const VertexHandle va = fh->vertex(tr. cw(i));
  const VertexHandle vb = fh->vertex(tr.ccw(i));

  return !isOutsideOfCircle(vi, vb, va, mvi);
}

BOOLEAN
_CircleTestCriterion::
isEncroached(const _ConstrainedMesh& tr,
             const VertexHandle& va,
             const VertexHandle& vb) const
{
  FaceHandle fh = NULL;
  int i = 0;
  tr.isEdge(va, vb, fh, i);

  VertexHandle vi = NULL;
  VertexHandle mvi = NULL;

  if(findOppositeVertices(tr, fh, i, vi, mvi)) {
    return FALSE;
  }

  return !isOutsideOfCircle(vi, vb, va, mvi);
}

BOOLEAN
_CircleTestCriterion::
findOppositeVertices(const _ConstrainedMesh& tr,
                     const FaceHandle& fh,
                     const int i,
                     VertexHandle& vi,
                     VertexHandle& mvi) const
{
  vi = fh->vertex(i);
  mvi = tr.tds().mirrorVertex(fh, i);

  return ( tr.isInfinite(vi) || tr.isInfinite(mvi) );
}

BOOLEAN
_CircleTestCriterion::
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
