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
// Author(s)     : Mariette Yvinec, Jean-Daniel Boissonnat

// References:
// [BOIS2002] Boissonnat, J.-D. et al. "Triangulations in CGAL". Computational
//     Geometry 22(1-3), 2002, pp. 5-19.
// [LEE1986] Lee, D. T. and Lin, A. K. "Generalized Delaunay Triangulation for
//     Planar Graphs". Discrete & Computational Geometry 1, 1986, pp. 201-217.
// [SHEW2015] Shewchuk, J. R. and Brown, B. C. "Fast Segment Insertion and
//     Incremental Construction of Constrained Delaunay Triangulations".
//     Computational Geometry 48(8), 2015, pp. 554-574.

#ifndef CGAL_CSTR_TRNG_2_H
#define CGAL_CSTR_TRNG_2_H

#include <stddef.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/linealAlgebra/Vector2Dd.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/constrainedDelaunay/_Triangulation2.h"

/**
 * Constrained triangulation, as described in section [BOIS2002].2.1: some of its edges, the
 * constraints, are part of the input. They are only divided when a vertex is inserted on them, or
 * when they cross each other.
 *
 * The status of an edge is stored in its two faces (section [BOIS2002].3), so most of the methods
 * of this class extend the ones of `_Triangulation2` to keep both copies.
 *
 * The constraints are inserted one by one, as described in sections [SHEW2015].1 and [SHEW2015].3
 * (see `insertConstraint`). The result is any triangulation with those edges, that is, a
 * triangulation T(G) of a planar straight-line graph G, from definition 1 of section [LEE1986].2.
 * The subclass `_ConstrainedDelaunayTriangulation2` makes it the generalized Delaunay one, from
 * definition 2 of the same section.
 */
class _ConstrainedTriangulation2
  : public _Triangulation2
{
public:
  typedef Vector2Dd                                        Point;
  typedef _HandlePair<_DelaunayMeshFaceBase2*, int>        Edge;
  typedef _DelaunayMeshVertexBase2*                        VertexHandle;
  typedef _DelaunayMeshFaceBase2*                          FaceHandle;
  typedef _Triangulation2::LocateType                      LocateType;
  typedef _Triangulation2::FiniteEdgesIterator             FiniteEdgesIterator;
  typedef _TriangulationDsFaceCirculator2                  FaceCirculator;
  typedef _TriangulationDsEdgeCirculator2                  EdgeCirculator;
  typedef _TriangulationLineFaceCirculator2                LineFaceCirculator;

  typedef ArrayList<_HandlePair<_DelaunayMeshFaceBase2*, int> >  ListEdges;
  typedef ArrayList<_DelaunayMeshFaceBase2*>                     ListFaces;
  typedef _HandlePair<_DelaunayMeshVertexBase2*, _DelaunayMeshVertexBase2*>  VertexPair;

  _ConstrainedTriangulation2() { }

  //TODO Is that destructor correct ?
  virtual ~_ConstrainedTriangulation2() {}

  // INSERTION
  VertexHandle insert(const Point& p,
                      FaceHandle start = NULL );
  VertexHandle insert(const Point& p,
                      LocateType lt,
                      FaceHandle loc,
                      int li );

  void insertConstraint(VertexHandle va, VertexHandle  vb);

  void remove(VertexHandle  v);
  void removeConstrainedEdge(FaceHandle f, int i);

  // QUERY
  BOOLEAN isConstrained(Edge e) const;
  BOOLEAN areThereIncidentConstraints(VertexHandle v) const;

protected:
  virtual VertexHandle virtualInsert(const Point& a,
                                     FaceHandle start = NULL);
  virtual VertexHandle virtualInsert(const Point& a,
                                     LocateType lt,
                                     FaceHandle loc,
                                     int li );
  void updateConstraintsIncident(VertexHandle va,
                                 VertexHandle c1,
                                 VertexHandle c2);
  void clearConstraintsIncident(VertexHandle va);
  void updateConstraintsOpposite(VertexHandle va);
  void updateConstraints(const ListEdges &hole);

  void markConstraint(FaceHandle fr, int i);

  virtual VertexHandle intersect(FaceHandle f, int i,
                                 VertexHandle vaa,
                                 VertexHandle vbb);

  VertexHandle insertIntersection(FaceHandle f, int i,
                                  VertexHandle vaa,
                                  VertexHandle vbb,
                                  VertexHandle vcc,
                                  VertexHandle vdd,
                                  const Point& pa,
                                  const Point& pb,
                                  const Point& pc,
                                  const Point& pd);

  BOOLEAN intersectionNotInTheTwoTriangles(FaceHandle f, int i,
                                           const Point& pc,
                                           const Point& pd,
                                           const Point& pi) const;

public:
// made public for Laurent  to find out deleted faces
// when inserting a constraint with most probably
// no intersection
  BOOLEAN findIntersectedFaces(VertexHandle va,
                            VertexHandle vb,
                            ListFaces & intersectedFaces,
                            ListEdges & listAb,
                            ListEdges & listBa,
                            VertexHandle& vi);
protected:
  virtual void triangulateHole(ListFaces& intersectedFaces,
                               ListEdges& conflictBoundaryAb,
                               ListEdges& conflictBoundaryBa);

  void triangulateHole(ListFaces& intersectedFaces,
                       ListEdges& conflictBoundaryAb,
                       ListEdges& conflictBoundaryBa,
                       ListEdges& newEdges);

  void triangulateHalfHole(ListEdges & listEdges,
                           ListEdges & newEdges);

  void remove1D(VertexHandle v);

public:

  VertexHandle starHole(const Point& p,
                        const ListEdges& boundary,
                        const ListFaces& reusable);
};

#endif //CGAL_CSTR_TRNG_2_H
