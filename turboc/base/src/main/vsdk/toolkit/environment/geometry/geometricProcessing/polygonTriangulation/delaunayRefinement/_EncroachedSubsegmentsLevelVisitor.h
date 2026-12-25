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
// [RINE2007] Rineau, L. and Yvinec, M. "A generic software design for Delaunay
//     refinement meshing". Computational Geometry 38(1-2), 2007, pp. 100-110.
// [SHEW2002] Shewchuk, J. R. "Delaunay Refinement Algorithms for Triangular
//     Mesh Generation". Computational Geometry 22(1-3), 2002, pp. 21-74.

#ifndef CGAL_ENCROACHED_LEVEL_VISITOR_H
#define CGAL_ENCROACHED_LEVEL_VISITOR_H

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/encroachedSegments/_EncroachedSubsegmentsLevelWithClusters.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/mesherLevel/_MesherLevelVisitors.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/delaunayRefinement/_BadTrianglesLevel.h"

/**
 * Visitor of `_EncroachedSubsegmentsLevelBase` when it is called from `_BadTrianglesLevel`.
 *
 * As described in section [RINE2007].3.2, when a level inserts a point, the sets of elements to be
 * refined of the other levels have to be updated, and the visitors do it. It is Visitor_for_edges
 * from figure [RINE2007].1: it updates the set of bad faces after the division of an edge. It is
 * also part of the subroutine NewVertex, lines 54 and 55 of figure [SHEW2002].39.
 *
 * It also keeps the marks of the faces in the domain at each side of the edge, that the articles do
 * not have: they remove the triangles that are outside of the domain.
 */
class _EncroachedSubsegmentsLevelVisitor : public _NullMeshVisitor
{
private:
  // C++ port note: it is always empty in afterInsertion, because `beforeInsertion` changes the one
  // of another copy of the visitor (see `_MeshVisitorCopy`). It is the same in cpp.
  /// ARENA: face of the `_CompactContainer` of the triangulation; valid until it is erased.
  ArrayList<_DelaunayMeshFaceBase2*> zoneFaces;
  _BadTrianglesLevel& facesMesher;
  _EncroachedSubsegmentsLevelWithClusters& edgesMesher;
  _NullMeshVisitor& nullMeshVisitor;

public:
  _EncroachedSubsegmentsLevelVisitor(_BadTrianglesLevel& faces,
                                     _EncroachedSubsegmentsLevelWithClusters& edges,
                                     _NullMeshVisitor& null);

  /// OWN (return): new object; the caller deletes it.
  virtual _NullMeshVisitor* clone() const;

  virtual _NullMeshVisitor& previousLevel() { return nullMeshVisitor; }

  /**
   * Stores the vertices of the edge `e`, and whether the faces at its left and at its right are in
   * the domain.
   */
  virtual void beforeConflicts(const Edge& e, const Point&);

  virtual void beforeInsertion(const Edge&, const Point& p, Zone& z);

  /** Restore markers in the star of `vRef`, and adds its bad faces to the set of their level. */
  /// ARENA: `vRef`: vertex of the `_CompactContainer` of the triangulation; valid until it is
  /// erased.
  virtual void afterInsertion(const VertexHandle& vRef);
}; // end class _EncroachedSubsegmentsLevelVisitor

/**
 * This class is the visitor for _BadTrianglesLevel. It only links the one of the edges, with
 * `previousLevel` (section [RINE2007].3.2): the insertion of a circumcenter does not encroach upon
 * any edge, because it has been tested before.
 */
class _BadTrianglesLevelVisitor : public _NullMeshVisitor
{
private:
  _EncroachedSubsegmentsLevelVisitor previous;

public:
  _BadTrianglesLevelVisitor(_BadTrianglesLevel& faces,
                            _EncroachedSubsegmentsLevelWithClusters& edges,
                            _NullMeshVisitor& null);

  /// OWN (return): new object; the caller deletes it.
  virtual _NullMeshVisitor* clone() const;

  virtual _NullMeshVisitor& previousLevel() { return previous; }
}; // end class _BadTrianglesLevelVisitor

#endif // CGAL_ENCROACHED_LEVEL_VISITOR_H
