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
makeHole(VertexHandle v, ArrayList<Edge>& hole)
{
  ArrayList<FaceHandle> toDelete;

  FaceHandle f = NULL, fn = NULL;
  int i, in ;
  VertexHandle vv = NULL;

  FaceCirculator fc = triangulation.incidentFaces(v);
  FaceCirculator done(fc);
  do {
    f = fc; fc++;
    i = f->index(v);
    fn = f->neighbor(i);
    in = fn->index(f);
    vv = f->vertex(triangulation.cw(i));
    vv->setFace(fn);
    vv = f->vertex(triangulation.ccw(i));
    vv->setFace(fn);
    fn->setNeighbor(in, (_DelaunayMeshFaceBase2 *)NULL);
    hole.add(Edge(fn,in));
    toDelete.add(f);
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

  FaceHandle ff = NULL, fn = NULL;
  int i, ii, in;

  // The last hole is the next one to be filled.
  ArrayList<Hole> holeList;
  holeList.add(firstHole);

  while( ! holeList.isEmpty())
  {
    Hole& hole = holeList.get(holeList.size() - 1);

    // if the hole has only three edges, create the triangle
    if (hole.size() == 3) {
      triangulation.createFace(hole.get(0).first, hole.get(0).second,
                               hole.get(1).first, hole.get(1).second,
                               hole.get(2).first, hole.get(2).second);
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
      ff = hole.get(0).first;
      ii = hole.get(0).second;
      if ( triangulation.isInfinite(ff->vertex(triangulation.cw(ii))) ||
           triangulation.isInfinite(ff->vertex(triangulation.ccw(ii)))) {
        hole.add(hole.get(0));
        hole.remove(0L);
      }
      else finite=TRUE;
    }

    // take the first neighboring face and pop it;
    ff = hole.get(0).first;
    ii = hole.get(0).second;
    hole.remove(0L);

    VertexHandle q0 = ff->vertex(triangulation.cw(ii));
    VertexHandle q1 = ff->vertex(triangulation.ccw(ii));
    VertexHandle qi = triangulation.infiniteVertex();
    const Point& p0 = q0->point();
    const Point& p1 = q1->point();

    long cutAfter = 0;

    // if tested vertex is c with respect to the vertex opposite
    // to NULL neighbor,
    // stop at the before last face;
    for(long hit = 0; hit < hole.size() - 1; ++hit) {
      fn = hole.get(hit).first;
      in = hole.get(hit).second;
      VertexHandle vv = fn->vertex(triangulation.ccw(in));
      if (triangulation.isInfinite(vv)) {
        if(triangulation.isInfinite(qi)) cutAfter = hit;
      }
      else {     // vv is a finite vertex
        const Point & p = vv->point();
        if (triangulation.orientation(p0,p1,p) == COUNTERCLOCKWISE) {
          if (triangulation.isInfinite(qi)) { qi=vv; cutAfter=hit;}
          else if (triangulation.sideOfOrientedCircle(p0,p1,qi->point(),p,TRUE) ==
                   ON_POSITIVE_SIDE) { qi=vv; cutAfter=hit;}
        }
      }
    }

    // create new triangle and update adjacency relations
    FaceHandle newf = NULL;

    //update the hole and push back in the HoleList stack
    // if qi belongs to the neighbor following or preceding *f
    // the hole remain a single hole
    // otherwise it is split in two holes

    fn = hole.get(0).first;
    in = hole.get(0).second;
    if (fn->hasVertex(qi, i) && i == fn->ccw(in)) {
      newf = triangulation.createFace(ff,ii,fn,in);
      hole.set(0, Edge(newf,1));
    }
    else{
      const long last = hole.size() - 1;
      fn = hole.get(last).first;
      in = hole.get(last).second;
      if (fn->hasVertex(qi, i) && i== fn->cw(in)) {
        newf = triangulation.createFace(fn,in,ff,ii);
        hole.set(last, Edge(newf,1));
      }
      else {
        // split the hole in two holes
        newf = triangulation.createFace(ff,ii,qi);
        Hole newHole;
        newHole.add(Edge(newf,0));
        long k;
        for(k = 0; k <= cutAfter; ++k)
          newHole.add(hole.get(k));

        Hole rest;
        rest.add(Edge(newf,1));
        for(k = cutAfter + 1; k < hole.size(); ++k)
          rest.add(hole.get(k));
        hole = rest;
        holeList.add(newHole);
      }
    }
  }
}
