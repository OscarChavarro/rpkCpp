// Copyright (c) 2012  INRIA Sophia-Antipolis (France).
// All rights reserved.
//
// This file is part of CGAL (www.cgal.org).
//
// $URL$
// $Id$
// SPDX-License-Identifier: GPL-3.0-or-later OR LicenseRef-Commercial
//
//
// Author(s)     : Andreas Fabri, Mariette Yvinec

// References:
// [SHEW2015] Shewchuk, J. R. and Brown, B. C. "Fast Segment Insertion and
//     Incremental Construction of Constrained Delaunay Triangulations".
//     Computational Geometry 48(8), 2015, pp. 554-574.

#ifndef CGAL_CSTR_TRNG_PLUS_2_H
#define CGAL_CSTR_TRNG_PLUS_2_H

#include <stddef.h>

#include "java/util/Comparator.h"
#include "java/util/TreeMap.txx"
#include "vsdk/toolkit/common/linealAlgebra/Vector2Dd.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/_ConstrainedMesh.h"

/**
 * Constrained triangulation that remembers how many of the inserted constraints cover each
 * constrained edge. It is not in an article. The insertion of the constraints is the one of
 * `_ConstrainedTriangulation2::insertConstraint`, that follows section [SHEW2015].3, and it keeps
 * the count when a constraint is divided.
 *
 * Segments, inserted with `insertSegmentConstraint`, are not counted: each constrained edge
 * remembers the lowest segment that covers it, if any. It is the role of the constraint ids of
 * CGAL's `Constrained_triangulation_plus_2`, reduced to what the triangulators need.
 */
class _ConstrainedTriangulationPlus2
  : public _ConstrainedMesh
{
public:
  // Constrained edge, regardless of its orientation. There is at most one
  // vertex at each position.
  //
  // C++ port note: it is public for the overload that gives its natural order,
  // and it has a constructor without arguments because the collections need it.
  class Subconstraint {
  private:
    Vector2Dd first;
    Vector2Dd second;

  public:
    Subconstraint() { }
    Subconstraint(const Vector2Dd& p, const Vector2Dd& q);

    int compareTo(const Subconstraint& other) const;
  };

private:
  // Number of constraints that cover each subconstraint.
  TreeMap<_ConstrainedTriangulationPlus2::Subconstraint, long> multiplicities;

  // Lowest segment that covers each subconstraint, if one does.
  TreeMap<_ConstrainedTriangulationPlus2::Subconstraint, int> lowestSegments;

public:
  typedef Vector2Dd                                        Point;
  typedef _HandlePair<_DelaunayMeshFaceBase2*, int>        Edge;
  typedef _DelaunayMeshVertexBase2*                        VertexHandle;
  typedef _DelaunayMeshFaceBase2*                          FaceHandle;
  typedef _Triangulation2::LocateType                      LocateType;
  typedef ArrayList<_HandlePair<_DelaunayMeshFaceBase2*, int> >  ListEdges;
  typedef ArrayList<_DelaunayMeshFaceBase2*>                     ListFaces;
  typedef _HandlePair<_DelaunayMeshVertexBase2*, _DelaunayMeshVertexBase2*>  VertexPair;

  _ConstrainedTriangulationPlus2() { }

  virtual ~_ConstrainedTriangulationPlus2() {}

  // INSERTION
  /// ARENA: `startRef`: face of the `_CompactContainer` of the triangulation; valid until it is
  /// erased.
  /// ARENA (return): vertex of the `_CompactContainer` of the triangulation; valid until it is
  /// erased.
  VertexHandle insert(const Point& a,
                      FaceHandle startRef = NULL );
  /// ARENA: `locRef`: face of the `_CompactContainer` of the triangulation; valid until it is
  /// erased.
  /// ARENA (return): vertex of the `_CompactContainer` of the triangulation; valid until it is
  /// erased.
  VertexHandle insert(const Point& p,
                      LocateType lt,
                      FaceHandle locRef, int li );

  /// ARENA: `vaRef`, `vbRef`: vertex of the `_CompactContainer` of the triangulation; valid until
  /// it is erased.
  void insertConstraint(VertexHandle vaRef, VertexHandle vbRef);

  // Inserts the segment [va, vb] without counting it, and remembers its index.
  /// ARENA: `vaRef`, `vbRef`: vertex of the `_CompactContainer` of the triangulation; valid until
  /// it is erased.
  void insertSegmentConstraint(VertexHandle vaRef, VertexHandle vbRef, int segment);

  /// ARENA: `fRef`: face of the `_CompactContainer` of the triangulation; valid until it is erased.
  /// ARENA: `vaaRef`, `vbbRef`: vertex of the `_CompactContainer` of the triangulation; valid until
  /// it is erased.
  /// ARENA (return): vertex of the `_CompactContainer` of the triangulation; valid until it is
  /// erased.
  virtual VertexHandle intersect(FaceHandle fRef, int i,
                                 VertexHandle vaaRef,
                                 VertexHandle vbbRef);

  // Number of constraints that cover the constrained edge [va, vb].
  /// ARENA: `vaRef`, `vbRef`: vertex of the `_CompactContainer` of the triangulation; valid until
  /// it is erased.
  long numberOfEnclosingConstraints(VertexHandle vaRef, VertexHandle vbRef) const;

  // Lowest segment that covers the constrained edge [va, vb], or -1.
  /// ARENA: `vaRef`, `vbRef`: vertex of the `_CompactContainer` of the triangulation; valid until
  /// it is erased.
  int lowestEnclosingSegment(VertexHandle vaRef, VertexHandle vbRef) const;

protected:
  /// ARENA: `vaaRef`, `vbbRef`: vertex of the `_CompactContainer` of the triangulation; valid until
  /// it is erased.
  void insertSubconstraint(VertexHandle vaaRef, VertexHandle vbbRef);

private:
  /// ARENA: `vaRef`, `vbRef`: vertex of the `_CompactContainer` of the triangulation; valid until
  /// it is erased.
  void addMultiplicity(VertexHandle vaRef, VertexHandle vbRef, long count);

  /// ARENA: `vaRef`, `vbRef`: vertex of the `_CompactContainer` of the triangulation; valid until
  /// it is erased.
  void addSegment(VertexHandle vaRef, VertexHandle vbRef, int segment);

  // Replaces the subconstraint [va, vb], if there is one, by [va, vc] and [vc, vb].
  /// ARENA: `vaRef`, `vbRef`, `vcRef`: vertex of the `_CompactContainer` of the triangulation;
  /// valid until it is erased.
  void splitConstraint(VertexHandle vaRef, VertexHandle vbRef, VertexHandle vcRef);
};

inline int
_naturalOrderValueLess(const _ConstrainedTriangulationPlus2::Subconstraint& a,
                       const _ConstrainedTriangulationPlus2::Subconstraint& b)
{
  return a.compareTo(b) < 0;
}

#endif //CGAL_CSTR_TRNG_PLUS_2_H
