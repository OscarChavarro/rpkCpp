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
             const FaceHandle& fhRef,
             const int i) const
{
  /// ARENA: vertex of the `_CompactContainer` of the triangulation; valid until it is erased.
  VertexHandle viRef = NULL;
  /// ARENA: vertex of the `_CompactContainer` of the triangulation; valid until it is erased.
  VertexHandle mviRef = NULL;

  if(findOppositeVertices(tr, fhRef, i, viRef, mviRef)) {
    return FALSE;
  }

  /// ARENA: vertex of the `_CompactContainer` of the triangulation; valid until it is erased.
  const VertexHandle vaRef = fhRef->vertex(tr. cw(i));
  /// ARENA: vertex of the `_CompactContainer` of the triangulation; valid until it is erased.
  const VertexHandle vbRef = fhRef->vertex(tr.ccw(i));

  return !isOutsideOfCircle(viRef, vbRef, vaRef, mviRef);
}

BOOLEAN
_CircleTestCriterion::
isEncroached(const _ConstrainedMesh& tr,
             const VertexHandle& vaRef,
             const VertexHandle& vbRef) const
{
  /// ARENA: face of the `_CompactContainer` of the triangulation; valid until it is erased.
  FaceHandle fhRef = NULL;
  int i = 0;
  tr.isEdge(vaRef, vbRef, fhRef, i);

  /// ARENA: vertex of the `_CompactContainer` of the triangulation; valid until it is erased.
  VertexHandle viRef = NULL;
  /// ARENA: vertex of the `_CompactContainer` of the triangulation; valid until it is erased.
  VertexHandle mviRef = NULL;

  if(findOppositeVertices(tr, fhRef, i, viRef, mviRef)) {
    return FALSE;
  }

  return !isOutsideOfCircle(viRef, vbRef, vaRef, mviRef);
}

BOOLEAN
_CircleTestCriterion::
findOppositeVertices(const _ConstrainedMesh& tr,
                     const FaceHandle& fhRef,
                     const int i,
                     VertexHandle& viRef,
                     VertexHandle& mviRef) const
{
  viRef = fhRef->vertex(i);
  mviRef = tr.tds().mirrorVertex(fhRef, i);

  return ( tr.isInfinite(viRef) || tr.isInfinite(mviRef) );
}

BOOLEAN
_CircleTestCriterion::
isOutsideOfCircle(const VertexHandle& vpRef,
                  const VertexHandle& vqRef,
                  const VertexHandle& vrRef,
                  const VertexHandle& vsRef) const
{
  const Point& p = vpRef->point();
  const Point& q = vqRef->point();
  const Point& r = vrRef->point();
  const Point& s = vsRef->point();

  // The circle criterion of section [LAWS1977].3.1.2 is the InCircle test of section
  // [GUIB1985].8, with the determinant of its lemma 8.1.
  return ( _PlanarPredicates::sideOfOrientedCircle(p, q, r, s) < 0 );
}
