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
// [DEVI1999] Devillers, O. "On Deletion in Delaunay Triangulations". Proc. 15th
//     Annual Symposium on Computational Geometry, ACM, 1999, pp. 181-188.

#ifndef CGAL_DELAUNAY_HOLE_FILLER_H
#define CGAL_DELAUNAY_HOLE_FILLER_H

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/constrainedDelaunay/_Triangulation2.h"

/**
 * Deletion of a vertex of a Delaunay triangulation, as described in section [DEVI1999].2. It has
 * two steps: `makeHole` removes the triangles incident to the vertex, and `fillHole` triangulates
 * the polygon that they leave.
 */
class _DelaunayHoleFiller
{
  typedef Vector2Dd Point;
  typedef _HandlePair<_DelaunayMeshFaceBase2*, int> Edge;
  typedef _DelaunayMeshVertexBase2* VertexHandle;
  typedef _DelaunayMeshFaceBase2* FaceHandle;
  typedef _TriangulationDsFaceCirculator2 FaceCirculator;

  _Triangulation2& triangulation;

public:
  explicit _DelaunayHoleFiller(_Triangulation2& tr) : triangulation(tr) {}

  /// ARENA: `vRef`: vertex of the `_CompactContainer` of the triangulation; valid until it is
  /// erased.
  void makeHole(VertexHandle vRef, ArrayList<Edge>& hole);
  void fillHole(const ArrayList<Edge>& firstHole);
};

#endif // CGAL_DELAUNAY_HOLE_FILLER_H
