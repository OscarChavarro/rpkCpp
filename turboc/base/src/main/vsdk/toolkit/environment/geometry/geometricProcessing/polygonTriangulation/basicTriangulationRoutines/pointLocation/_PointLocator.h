// Copyright (c) 1997-2010  INRIA Sophia-Antipolis (France).
// All rights reserved.
//
// This file is part of CGAL (www.cgal.org).
//
// $URL$
// $Id$
// SPDX-License-Identifier: GPL-3.0-or-later OR LicenseRef-Commercial
//
// Author(s)     : Olivier Devillers, Mariette Yvinec

// References:
// [BOIS2002] Boissonnat, J.-D. et al. "Triangulations in CGAL". Computational
//     Geometry 22(1-3), 2002, pp. 5-19.
// [DEVI2002] Devillers, O., Pion, S. and Teillaud, M. "Walking in a
//     Triangulation". International Journal of Foundations of Computer Science
//     13(2), 2002, pp. 181-199.
// [FUNK2005] Funke, S., Mehlhorn, K. and Naher, S. "Structural filtering: a
//     paradigm for efficient and exact geometric programs". Computational
//     Geometry 31(3), 2005, pp. 179-194.
// [LAWS1977] Lawson, C. L. "Software for C1 Surface Interpolation". JPL
//     Publication 77-30, 1977. Also in Mathematical Software III, Academic
//     Press, 1977, pp. 161-194.

#ifndef CGAL_POINT_LOCATOR_H
#define CGAL_POINT_LOCATOR_H

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/constrainedDelaunay/_Triangulation2.h"

/**
 * Point location in a triangulation: finds the face, the edge or the vertex where a point is. It
 * does not have any search structure besides the triangulation itself, where it walks from face to
 * face, as described in [DEVI2002]. The steps are the ones of section [FUNK2005].2: see `locate`.
 *
 * Correspondence with the articles:
 * - stochastic walk, section [DEVI2002].5.1: `walkIn2D`, with exact predicates.
 * - remembering visibility walk, section [DEVI2002].5.1: `inexactLocate`, with cheap ones.
 * - structural filtering, section [FUNK2005].4.2: `locate`, that joins both of them.
 */
class _PointLocator
{
  typedef Vector2Dd Point;
  typedef _DelaunayMeshVertexBase2* VertexHandle;
  typedef _DelaunayMeshFaceBase2* FaceHandle;
  typedef _Triangulation2::LocateType LocateType;
  typedef _Triangulation2::FiniteEdgesIterator FiniteEdgesIterator;

  // For the walk with cheap predicates, that may cycle.
  enum { MAXIMUM_STEPS = 2500 };

  const _Triangulation2& triangulation;

public:
  explicit _PointLocator(const _Triangulation2& tr) : triangulation(tr) {}

  /**
   * Point location with structural filtering, as described in section [FUNK2005].2 and, for
   * Delaunay triangulations, in section [FUNK2005].4.2. It is a search step: it does not change the
   * triangulation, so its predicates may err as long as the final answer is right. It has two
   * parts:
   * - `inexactLocate` searches with the "cheap" predicates, that are evaluated with floating point
   *   arithmetic and without a bound of the error.
   * - `exactLocate` checks the answer with the "expensive" predicates, that are always right. It
   *   is done with the orientations of the point with respect to the three sides of the triangle.
   *   When one of them fails, the repair is to walk across that side, until the right triangle is
   *   reached.
   *
   * The update steps, that are the insertions and the flips, only use exact predicates, so an error
   * of the search never damages the triangulation.
   */
  /// ARENA: `startRef`: face of the `_CompactContainer` of the triangulation; valid until it is
  /// erased.
  /// BORROW (return): result of `_PointLocator::exactLocate`; never deleted by the caller.
  FaceHandle
  locate(const Point& p, LocateType& lt, int& li, FaceHandle startRef) const
  {
    return exactLocate(p, lt, li, inexactLocate(p, startRef, MAXIMUM_STEPS));
  }

private:
  /// ARENA: `startRef`: face of the `_CompactContainer` of the triangulation; valid until it is
  /// erased.
  /// ARENA (return): face of the `_CompactContainer` of the triangulation; valid until it is
  /// erased.
  FaceHandle exactLocate(const Point& p, LocateType& lt, int& li, FaceHandle startRef) const;
  /// ARENA: `startRef`: face of the `_CompactContainer` of the triangulation; valid until it is
  /// erased.
  /// ARENA (return): face of the `_CompactContainer` of the triangulation; valid until it is
  /// erased.
  FaceHandle inexactLocate(const Point& t, FaceHandle startRef, int remainingSteps) const;
  /// ARENA (return): face of the `_CompactContainer` of the triangulation; valid until it is
  /// erased.
  FaceHandle locateIn1D(const Point& t, LocateType& lt, int& li) const;
  /// ARENA: `cRef`: face of the `_CompactContainer` of the triangulation; valid until it is erased.
  /// ARENA (return): face of the `_CompactContainer` of the triangulation; valid until it is
  /// erased.
  FaceHandle walkIn2D(FaceHandle cRef, const Point& t, LocateType& lt, int& li) const;
  BOOLEAN hasInexactNegativeOrientation(const Point& p, const Point& q, const Point& r) const;
};

#endif // CGAL_POINT_LOCATOR_H
