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

#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/constrainedDelaunay/_Sign.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/holeFilling/_DelaunayHoleFiller.h"

/**
 * First step of a deletion, as described in section [DEVI1999].2: removes the vertex and the
 * triangles incident to it, which leaves a star-shaped polygon to be triangulated. `hole` has its
 * edges in counterclockwise order, each one with its face outside of the hole.
 */
void
_DelaunayHoleFiller::
makeHole(VertexHandle vRef, ArrayList<Edge>& hole)
{
  ArrayList<FaceHandle> toDelete;

  /// ARENA: `fRef`, `fnRef`: face of the `_CompactContainer` of the triangulation; valid until it
  /// is erased.
  FaceHandle fRef = NULL, fnRef = NULL;
  int i, in ;
  /// ARENA: vertex of the `_CompactContainer` of the triangulation; valid until it is erased.
  VertexHandle vvRef = NULL;

  FaceCirculator fc = triangulation.incidentFaces(vRef);
  FaceCirculator done(fc);
  do {
    fRef = fc; fc++;
    i = fRef->index(vRef);
    fnRef = fRef->neighbor(i);
    in = fnRef->index(fRef);
    vvRef = fRef->vertex(triangulation.cw(i));
    vvRef->setFace(fnRef);
    vvRef = fRef->vertex(triangulation.ccw(i));
    vvRef->setFace(fnRef);
    fnRef->setNeighbor(in, (_DelaunayMeshFaceBase2 *)NULL);
    hole.add(Edge(fnRef,in));
    toDelete.add(fRef);
  } while(fc != done);

  for(long k = 0; k < toDelete.size(); ++k) {
    triangulation.deleteFace(toDelete.get(k));
  }
}

/**
 * Delaunay triangulation of the hole that is left by a vertex. It is the "Edge completion" of
 * section [DEVI1999].4.1: given an edge q0 q1 of the hole, finds the vertex q_i that completes its
 * Delaunay triangle, with an incircle test for each one of the other vertices. The triangle
 * divides the polygon in two holes, that are filled in the same way.
 *
 * `q0` and `q1` are the ones of the article, `qi` is the best candidate to q_i, and `cutAfter` its
 * position.
 *
 * With respect to the article, there is a stack of holes, `holeList`, instead of recursion. The
 * hole may also have the infinite vertex, when the deleted one was in the convex hull: it is only
 * chosen when there is not any finite vertex at the left side of the edge.
 *
 * The cost is quadratic in the degree of the vertex, but for degrees less than 9 it needs fewer
 * incircle tests than the main algorithm of the article, a priority queue of ears (section
 * [DEVI1999].4.1).
 */
void
_DelaunayHoleFiller::
fillHole(const ArrayList<Edge>& firstHole)
{
  typedef ArrayList<Edge> Hole;

  /// ARENA: `ffRef`, `fnRef`: face of the `_CompactContainer` of the triangulation; valid until it
  /// is erased.
  FaceHandle ffRef = NULL, fnRef = NULL;
  int i, ii, in;

  // The last hole is the next one to be filled.
  ArrayList<Hole> holeList;
  holeList.add(firstHole);

  while( ! holeList.isEmpty())
  {
    Hole& hole = holeList.get(holeList.size() - 1);

    // if the hole has only three edges, create the triangle
    if (hole.size() == 3) {
      triangulation.createFace(hole.get(0).getFirst(), hole.get(0).getSecond(),
                               hole.get(1).getFirst(), hole.get(1).getSecond(),
                               hole.get(2).getFirst(), hole.get(2).getSecond());
      holeList.remove(holeList.size() - 1);
      continue;
    }

    // else find an edge with two finite vertices
    // on the hole boundary
    // and the new triangle adjacent to that edge
    // cut the hole and push it back

    // first, ensure that a neighboring face
    // whose vertices on the hole boundary are finite
    // is the first of the hole
    BOOLEAN finite= FALSE;
    while (!finite){
      ffRef = hole.get(0).getFirst();
      ii = hole.get(0).getSecond();
      if ( triangulation.isInfinite(ffRef->vertex(triangulation.cw(ii))) ||
           triangulation.isInfinite(ffRef->vertex(triangulation.ccw(ii)))) {
        hole.add(hole.get(0));
        hole.remove(0L);
      }
      else finite=TRUE;
    }

    // take the first neighboring face and pop it;
    ffRef = hole.get(0).getFirst();
    ii = hole.get(0).getSecond();
    hole.remove(0L);

    /// ARENA: vertex of the `_CompactContainer` of the triangulation; valid until it is erased.
    VertexHandle q0Ref = ffRef->vertex(triangulation.cw(ii));
    /// ARENA: vertex of the `_CompactContainer` of the triangulation; valid until it is erased.
    VertexHandle q1Ref = ffRef->vertex(triangulation.ccw(ii));
    /// ARENA: vertex of the `_CompactContainer` of the triangulation; valid until it is erased.
    VertexHandle qiRef = triangulation.infiniteVertex();
    const Point& p0 = q0Ref->point();
    const Point& p1 = q1Ref->point();

    long cutAfter = 0;

    // if tested vertex is c with respect to the vertex opposite
    // to NULL neighbor,
    // stop at the before last face;
    for(long hit = 0; hit < hole.size() - 1; ++hit) {
      fnRef = hole.get(hit).getFirst();
      in = hole.get(hit).getSecond();
      /// ARENA: vertex of the `_CompactContainer` of the triangulation; valid until it is erased.
      VertexHandle vvRef = fnRef->vertex(triangulation.ccw(in));
      if (triangulation.isInfinite(vvRef)) {
        if(triangulation.isInfinite(qiRef)) cutAfter = hit;
      }
      else {     // vv is a finite vertex
        const Point & p = vvRef->point();
        if (triangulation.orientation(p0,p1,p) == COUNTERCLOCKWISE) {
          if (triangulation.isInfinite(qiRef)) { qiRef=vvRef; cutAfter=hit;}
          else if (triangulation.sideOfOrientedCircle(p0,p1,qiRef->point(),p,TRUE) ==
                   ON_POSITIVE_SIDE) { qiRef=vvRef; cutAfter=hit;}
        }
      }
    }

    // create new triangle and update adjacency relations
    /// ARENA: face of the `_CompactContainer` of the triangulation; valid until it is erased.
    FaceHandle newfRef = NULL;

    //update the hole and push back in the HoleList stack
    // if qi belongs to the neighbor following or preceding *f
    // the hole remain a single hole
    // otherwise it is split in two holes

    fnRef = hole.get(0).getFirst();
    in = hole.get(0).getSecond();
    if (fnRef->hasVertex(qiRef, i) && i == fnRef->ccw(in)) {
      newfRef = triangulation.createFace(ffRef,ii,fnRef,in);
      hole.set(0, Edge(newfRef,1));
    }
    else{
      const long last = hole.size() - 1;
      fnRef = hole.get(last).getFirst();
      in = hole.get(last).getSecond();
      if (fnRef->hasVertex(qiRef, i) && i== fnRef->cw(in)) {
        newfRef = triangulation.createFace(fnRef,in,ffRef,ii);
        hole.set(last, Edge(newfRef,1));
      }
      else {
        // split the hole in two holes
        newfRef = triangulation.createFace(ffRef,ii,qiRef);
        Hole newHole;
        newHole.add(Edge(newfRef,0));
        long k;
        for(k = 0; k <= cutAfter; ++k)
          newHole.add(hole.get(k));

        Hole rest;
        rest.add(Edge(newfRef,1));
        for(k = cutAfter + 1; k < hole.size(); ++k)
          rest.add(hole.get(k));
        hole = rest;
        holeList.add(newHole);
      }
    }
  }
}
