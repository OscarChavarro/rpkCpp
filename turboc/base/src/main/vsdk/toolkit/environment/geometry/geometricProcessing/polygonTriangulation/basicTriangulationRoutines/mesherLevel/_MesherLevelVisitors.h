// Copyright (c) 2005  INRIA Sophia-Antipolis (France).
// All rights reserved.
//
// This file is part of CGAL (www.cgal.org)
//
// $URL$
// $Id$
// SPDX-License-Identifier: LGPL-3.0-or-later OR LicenseRef-Commercial
//
//
// Author(s)     : Laurent RINEAU

// References:
// [RINE2007] Rineau, L. and Yvinec, M. "A generic software design for Delaunay
//     refinement meshing". Computational Geometry 38(1-2), 2007, pp. 100-110.

#ifndef CGAL_MESHER_LEVEL_VISITORS_H
#define CGAL_MESHER_LEVEL_VISITORS_H

#include "vsdk/toolkit/common/linealAlgebra/Vector2Dd.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/mesherLevel/_TriangulationMesherLevelTraits2.h"

/**
 * Trivial visitor whose methods do nothing: Null_visitor from section [RINE2007].3.2. The visitors
 * update the sets of elements to be refined of the other levels when one of them inserts a point.
 * They are linked with `previousLevel`, in the same way as the levels (figure [RINE2007].1). See
 * `_EncroachedSubsegmentsLevelVisitor`.
 */
class _NullMeshVisitor
{
public:
  typedef _HandlePair<_DelaunayMeshFaceBase2*, int> Edge;
  typedef _DelaunayMeshVertexBase2* VertexHandle;
  typedef _DelaunayMeshFaceBase2* FaceHandle;
  typedef Vector2Dd Point;
  typedef _TriangulationMesherZone2 Zone;

  virtual ~_NullMeshVisitor() {}

  /** New visitor with the same state. See `_MeshVisitorCopy`. */
  /// OWN (return): new object; the caller deletes it.
  virtual _NullMeshVisitor* clone() const { return new _NullMeshVisitor(*this); }

  virtual _NullMeshVisitor& previousLevel()
  {
    return *this;
  }

  virtual void beforeConflicts(const Edge&, const Point&) {}
  virtual void beforeConflicts(const FaceHandle&, const Point&) {}

  virtual void beforeInsertion(const Edge&, const Point&, Zone&) {}
  virtual void beforeInsertion(const FaceHandle&, const Point&, Zone&) {}

  virtual void afterInsertion(const VertexHandle&) {}

  virtual void afterNoInsertion(const Edge&, const Point&, const Zone&) {}
  virtual void afterNoInsertion(const FaceHandle&, const Point&, const Zone&) {}
}; // end class _NullMeshVisitor

/**
 * Copy of a visitor, that only lives as long as this object.
 *
 * C++ port note: in cpp the visitors are parameters by value of templates, so the methods of
 * `_MesherLevel` work with their own copy, and what a visitor changes in itself is not there in the
 * next call. The result of the refinement depends on it: see `_EncroachedSubsegmentsLevelVisitor`.
 */
class _MeshVisitorCopy
{
  /// OWN: deleted in `_MeshVisitorCopy::~_MeshVisitorCopy`.
  _NullMeshVisitor* visitor;

  _MeshVisitorCopy(const _MeshVisitorCopy&);
  _MeshVisitorCopy& operator=(const _MeshVisitorCopy&);

public:
  _MeshVisitorCopy(const _NullMeshVisitor& original) : visitor(original.clone()) {}
  ~_MeshVisitorCopy() { delete visitor; }

  _NullMeshVisitor& get() { return *visitor; }
};

#endif // CGAL_MESHER_LEVEL_VISITORS_H
