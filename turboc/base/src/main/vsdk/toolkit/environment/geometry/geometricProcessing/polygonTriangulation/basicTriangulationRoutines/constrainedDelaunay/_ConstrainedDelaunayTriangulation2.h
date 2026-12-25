// Copyright (c) 1997  INRIA Sophia-Antipolis (France).
// All rights reserved.
//
// This file is part of CGAL (www.cgal.org).
//
// $URL$
// $Id$
// SPDX-License-Identifier: GPL-3.0-or-later OR LicenseRef-Commercial
//
//
// Author(s)     : Mariette Yvinec, Jean Daniel Boissonnat

// References:
// [BOIS2002] Boissonnat, J.-D. et al. "Triangulations in CGAL". Computational
//     Geometry 22(1-3), 2002, pp. 5-19.
// [LEE1986] Lee, D. T. and Lin, A. K. "Generalized Delaunay Triangulation for
//     Planar Graphs". Discrete & Computational Geometry 1, 1986, pp. 201-217.
// [CHEW1987] Chew, L. P. "Constrained Delaunay Triangulations". Proc. 3rd
//     Annual Symposium on Computational Geometry, ACM, 1987, pp. 215-222.
// [LAWS1977] Lawson, C. L. "Software for C1 Surface Interpolation". JPL
//     Publication 77-30, 1977. Also in Mathematical Software III, Academic
//     Press, 1977, pp. 161-194.
// [GUIB1985] Guibas, L. and Stolfi, J. "Primitives for the Manipulation of
//     General Subdivisions and the Computation of Voronoi Diagrams". ACM
//     Transactions on Graphics 4(2), 1985, pp. 74-123.
// [SHEW2002] Shewchuk, J. R. "Delaunay Refinement Algorithms for Triangular
//     Mesh Generation". Computational Geometry 22(1-3), 2002, pp. 21-74.
// [SHEW2015] Shewchuk, J. R. and Brown, B. C. "Fast Segment Insertion and
//     Incremental Construction of Constrained Delaunay Triangulations".
//     Computational Geometry 48(8), 2015, pp. 554-574.
// [DEVI1999] Devillers, O. "On Deletion in Delaunay Triangulations". Proc. 15th
//     Annual Symposium on Computational Geometry, ACM, 1999, pp. 181-188.
// [DEVI2011] Devillers, O. and Teillaud, M. "Perturbations for Delaunay and
//     weighted Delaunay 3D triangulations". Computational Geometry 44(3), 2011,
//     pp. 160-168.

#ifndef CGAL_CDT_2_H
#define CGAL_CDT_2_H

#include <stddef.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.txx"
#include "java/util/Comparator.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector2Dd.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/constrainedDelaunay/_ConstrainedTriangulation2.h"

/**
 * Constrained Delaunay triangulation: it has all of the constrained edges, and it is as close as
 * possible to the Delaunay one. It is the generalized Delaunay triangulation GDT(G) of a planar
 * straight-line graph G = (V, E), that was introduced in section [LEE1986].2. Its current name is
 * the one of [CHEW1987], pages 215 and 216.
 *
 * Correspondence with section [LEE1986].2:
 * - Sides, the edges of E: the constrained edges.
 * - Delaunay edges: all the others. They are the only ones that can be flipped.
 * - Definition 2, circle criterion: the circle of each triangle does not contain in its interior
 *   any other vertex that is visible from the three vertices of the triangle. Two vertices are
 *   visible from each other if the segment between them does not intersect a side at an interior
 *   point. It is the constrained empty circle property from section [BOIS2002].2.1, that looks from
 *   the inside of the triangle.
 * - Lemma 4: it is enough to test each edge with its two triangles. When all the edges are locally
 *   optimal, the triangulation is GDT(G). The sides are locally optimal by default. See
 *   `isFlippable`.
 * - Theorem 1: among all the triangulations with those sides, GDT(G) has the largest sorted vector
 *   of the smallest angles of its triangles. In particular, its smallest angle is the largest one
 *   possible.
 * - Corollary 1: it is unique if there are not four cocircular vertices. Otherwise, the ties are
 *   broken as described below.
 *
 * The algorithms of sections [LEE1986].3 and [LEE1986].4, that use the visibility graph and divide
 * and conquer, are not the ones used here.
 *
 * It is built incrementally, and there are two ways to restore its property after an insertion.
 * Both of them are adapted to the constraints as described in section [SHEW2002].3.1, "simply by
 * never flipping or removing any subsegment":
 * - With flips. `insert` uses the ones of section [GUIB1985].10.1 around the new vertex, and
 *   `triangulateHole` uses the local optimization procedure of section [LAWS1977].3.1.5 on the
 *   triangles at the sides of a new constraint.
 * - With the Bowyer-Watson algorithm. `getConflictsAndBoundary` finds the triangles to be
 *   removed, and `starHole` joins the boundary of the hole with the new vertex. It is the one used
 *   by the Delaunay refinement, that needs to know those triangles before the insertion.
 *
 * The deletions follow sections [DEVI1999].2 and [DEVI1999].4.1 (see `remove2D`).
 *
 * The ties between cocircular points are broken with the symbolic perturbation of section
 * [DEVI2011].3.2 (see `_Triangulation2::sideOfOrientedCircle`).
 */
class _ConstrainedDelaunayTriangulation2
  : public  _ConstrainedTriangulation2
{
public:
  typedef Vector2Dd                                        Point;
  typedef _HandlePair<_DelaunayMeshFaceBase2*, int>        Edge;
  typedef _DelaunayMeshVertexBase2*                        VertexHandle;
  typedef _DelaunayMeshFaceBase2*                          FaceHandle;
  typedef _Triangulation2::LocateType                      LocateType;
  typedef ArrayList<_HandlePair<_DelaunayMeshFaceBase2*, int> >  ListEdges;
  typedef ArrayList<_DelaunayMeshFaceBase2*>                     ListFaces;

  _ConstrainedDelaunayTriangulation2() { }

  virtual ~_ConstrainedDelaunayTriangulation2() {}

  // FLIPS
  /// ARENA: `fRef`: face of the `_CompactContainer` of the triangulation; valid until it is erased.
  BOOLEAN isFlippable(FaceHandle fRef, int i, BOOLEAN perturb = TRUE) const;
  /// ARENA: `fRef`: face of the `_CompactContainer` of the triangulation; valid until it is erased.
  void flip(FaceHandle fRef, int i);
  /// ARENA: `vaRef`: vertex of the `_CompactContainer` of the triangulation; valid until it is
  /// erased.
  void flipAround(VertexHandle vaRef);
  /// ARENA: `fRef`: face of the `_CompactContainer` of the triangulation; valid until it is erased.
  void flipSuspectEdgesWithStack(FaceHandle fRef,int i);
  /// ARENA: `fRef`: face of the `_CompactContainer` of the triangulation; valid until it is erased.
  void flipSuspectEdge(FaceHandle fRef,int i, int depth=0);

  /// ARENA: `fhRef`: face of the `_CompactContainer` of the triangulation; valid until it is
  /// erased.
  BOOLEAN testConflict(const Point& p, FaceHandle fhRef) const;

  // INSERTION-REMOVAL
  /// ARENA: `startRef`: face of the `_CompactContainer` of the triangulation; valid until it is
  /// erased.
  /// ARENA (return): vertex of the `_CompactContainer` of the triangulation; valid until it is
  /// erased.
  VertexHandle insert(const Point & a, FaceHandle startRef = NULL);
  /// ARENA: `locRef`: face of the `_CompactContainer` of the triangulation; valid until it is
  /// erased.
  /// ARENA (return): vertex of the `_CompactContainer` of the triangulation; valid until it is
  /// erased.
  VertexHandle insert(const Point& p,
                      LocateType lt,
                      FaceHandle locRef, int li );

  /// ARENA: `vRef`: vertex of the `_CompactContainer` of the triangulation; valid until it is
  /// erased.
  void remove(VertexHandle vRef);

  /// ARENA: `vaRef`, `vbRef`: vertex of the `_CompactContainer` of the triangulation; valid until
  /// it is erased.
  void insertConstraint(VertexHandle vaRef, VertexHandle  vbRef)
  {
    _ConstrainedTriangulation2::insertConstraint(vaRef,vbRef);
  }

protected:
  /// ARENA: `startRef`: face of the `_CompactContainer` of the triangulation; valid until it is
  /// erased.
  /// ARENA (return): vertex of the `_CompactContainer` of the triangulation; valid until it is
  /// erased.
  virtual VertexHandle virtualInsert(const Point & a,
                                     FaceHandle startRef = NULL);
  /// ARENA: `locRef`: face of the `_CompactContainer` of the triangulation; valid until it is
  /// erased.
  /// ARENA (return): vertex of the `_CompactContainer` of the triangulation; valid until it is
  /// erased.
  virtual VertexHandle virtualInsert(const Point& a,
                                     LocateType lt,
                                     FaceHandle locRef,
                                     int li );
  /// ARENA: `vRef`: vertex of the `_CompactContainer` of the triangulation; valid until it is
  /// erased.
  void remove2D(VertexHandle vRef );
  virtual void triangulateHole(ListFaces& intersectedFaces,
                               ListEdges& conflictBoundaryAb,
                               ListEdges& conflictBoundaryBa);

public:
  // MESHING
  // suppressed meshing functions from here

public:

  /**
   * First part of the Bowyer-Watson algorithm for constrained triangulations, from section
   * [SHEW2002].3.1. Adds to `faces` the ones in conflict with p, and to `boundary` the edges of the
   * boundary of the hole that they form, seen from the outside. `starHole` is the second part.
   */
  /// ARENA: `startRef`: face of the `_CompactContainer` of the triangulation; valid until it is
  /// erased.
  void
  getConflictsAndBoundary(const Point& p,
                          ListFaces& faces,
                          ListEdges& boundary,
                          FaceHandle startRef = NULL) const;

public:
// made  public for the need of mesh2
// but not documented
  /** The same as `propagateConflicts`, with a stack for the deep recursions. */
  /// ARENA: `fhRef`: face of the `_CompactContainer` of the triangulation; valid until it is
  /// erased.
  void
  nonRecursivePropagateConflicts (const Point  &p,
                                  FaceHandle fhRef,
                                  int i,
                                  ListFaces& faces,
                                  ListEdges& boundary)  const;

  /**
   * Continues the search of the triangles whose circle contains the point through the edge (fh,i).
   * It does not cross the constrained edges: "a new vertex cannot cause a triangle to be deleted if
   * a subsegment occludes the visibility between the vertex and the triangle" (section
   * [SHEW2002].3.1).
   */
  /// ARENA: `fhRef`: face of the `_CompactContainer` of the triangulation; valid until it is
  /// erased.
  void
  propagateConflicts (const Point  &p,
                      FaceHandle fhRef,
                      int i,
                      ListFaces& faces,
                      ListEdges& boundary,
                      int depth=0)  const;

public:
  /**
   * Edge with the positions of its ends when it was created, that give its place among the edges to
   * be flipped. The order is an implementation detail: section [LAWS1977].3.2.1 ends with any.
   *
   * C++ port note: it is public for the overload that gives its natural order.
   */
  class PositionedEdge {
  private:
    Edge edge;
    Point first;
    Point second;

  public:
    // Only used by ArrayList
    PositionedEdge() { }

    explicit PositionedEdge(const Edge& e)
      : edge(e)
      , first(e.getFirst()->vertex(_TriangulationCwCcw2::ccw(e.getSecond()))->point())
      , second(e.getFirst()->vertex(_TriangulationCwCcw2::cw(e.getSecond()))->point())
    { }

    const Edge& getEdge() const { return edge; }

    int compareTo(const PositionedEdge& other) const;
  };

private:
  // The edge as seen from one of its two faces, always the same one.
  /// ARENA: `fRef`: face of the `_CompactContainer` of the triangulation; valid until it is erased.
  PositionedEdge canonicalEdge(FaceHandle fRef, int i) const;

public:
 /**
  * Makes the triangulation Delaunay by flipping edges until all of them are locally optimal, as
  * described in section [LAWS1977].3.2.1. Each flip ("swap" in the article) advances in a linear
  * order of the triangulations, and they are a finite number, so the process ends (theorem
  * [LAWS1977].3.2.1.1). Then no circle encloses a point of the set (theorem [LAWS1977].3.2.1.2).
  *
  * Section [LEE1986].2 proves that the same procedure is valid for constrained triangulations,
  * where the sides are never flipped. Lemma 3 is the one of the linear order, whose vectors have
  * the smallest angle of each triangle. From lemma 4, at the end no circle encloses a visible
  * point.
  *
  * `edgeSet` has the edges that are not locally optimal. A flip may only change the status of the
  * four edges of the quadrilateral around it.
  */
 void
 optimizeLocally(ListEdges & edges);
};

inline int
_naturalOrderValueLess(const _ConstrainedDelaunayTriangulation2::PositionedEdge& a,
                       const _ConstrainedDelaunayTriangulation2::PositionedEdge& b)
{
  return a.compareTo(b) < 0;
}

#endif // CGAL_CDT_2_H
