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

#include "java/util/ArrayDeque.h"
#include "java/util/TreeSet.txx"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/constrainedDelaunay/_ConstrainedDelaunayTriangulation2.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/holeFilling/_DelaunayHoleFiller.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/planar/_PlanarPredicates.h"

int
_ConstrainedDelaunayTriangulation2::PositionedEdge::
compareTo(const PositionedEdge& other) const
{
  const int order = _PlanarPredicates::compareXY(first, other.first);
  return order != 0 ? order : _PlanarPredicates::compareXY(second, other.second);
}

void
_ConstrainedDelaunayTriangulation2::
getConflictsAndBoundary(const Point& p,
                        ListFaces& faces,
                        ListEdges& boundary,
                        FaceHandle start) const {
  int li;
  LocateType lt;
  FaceHandle fh = locate(p,lt,li, start);
  switch(lt) {
  case _Triangulation2::OUTSIDE_AFFINE_HULL:
  case _Triangulation2::VERTEX:
    return;
  case _Triangulation2::FACE:
  case _Triangulation2::EDGE:
  case _Triangulation2::OUTSIDE_CONVEX_HULL:
    faces.add(fh);
    propagateConflicts(p,fh,0,faces,boundary);
    propagateConflicts(p,fh,1,faces,boundary);
    propagateConflicts(p,fh,2,faces,boundary);
  }
}

void
_ConstrainedDelaunayTriangulation2::
nonRecursivePropagateConflicts(const Point  &p,
                               FaceHandle fh,
                               int i,
                               ListFaces& faces,
                               ListEdges& boundary)  const
{
  ArrayDeque<Edge> stack;
  stack.push(Edge(fh, i));
  while(!stack.isEmpty()) {
    const Edge edge = stack.pop();
    fh = edge.first;
    i = edge.second;
    const FaceHandle fn = fh->neighbor(i);
    if ( fh->isConstrained(i) || ! testConflict(p,fn)) {
      boundary.add(Edge(fn, fn->index(fh)));
    } else {
      faces.add(fn);
      int j = fn->index(fh);
      stack.push(Edge(fn, cw(j)));
      stack.push(Edge(fn,ccw(j)));
    }
  }
}

void
_ConstrainedDelaunayTriangulation2::
propagateConflicts(const Point  &p,
                    FaceHandle fh,
                    int i,
                    ListFaces& faces,
                    ListEdges& boundary,
                    int depth)  const
{
  if ( depth==100) {
    nonRecursivePropagateConflicts(p,fh,i,faces,boundary);
    return;
  }
  FaceHandle fn = fh->neighbor(i);

  if ( fh->isConstrained(i) || ! testConflict(p,fn)) {
    boundary.add(Edge(fn, fn->index(fh)));
  } else {
    faces.add(fn);
    int j = fn->index(fh);
    propagateConflicts(p,fn,ccw(j),faces,boundary,depth+1);
    propagateConflicts(p,fn,cw(j),faces,boundary,depth+1);
  }
}

_ConstrainedDelaunayTriangulation2::PositionedEdge
_ConstrainedDelaunayTriangulation2::
canonicalEdge(FaceHandle f, int i) const
{
  const Edge edge(f, i);
  const Edge mirroredEdge(f->neighbor(i), mirrorIndex(f, i));
  const PositionedEdge e(edge);
  const PositionedEdge mirrored(mirroredEdge);
  if(e.compareTo(mirrored) < 0)
    return e;
  return mirrored;
}

void
_ConstrainedDelaunayTriangulation2::
optimizeLocally(ListEdges & edges) {
  // makes the triangulation Delaunay by flipping
  // List edges contains an initial list of edges to be flipped
  // Precondition : the output triangulation is Delaunay if the list
  // edges contains all edges of the input triangulation that need to be
  // flipped (plus possibly others)
  int i, indf, indn;
  FaceHandle ni = NULL, f = NULL;

  TreeSet<_ConstrainedDelaunayTriangulation2::PositionedEdge> edgeSet;

  Edge e[4];

  // initialization of the set of edges to be flip
  for (long k = 0; k < edges.size(); ++k) {
    f=edges.get(k).first;
    i=edges.get(k).second;
    if (isFlippable(f,i)) {
      edgeSet.add(canonicalEdge(f,i));
    }
  }

  // flip edges and updates the set of edges to be flipped
  while (!edgeSet.isEmpty()) {
    f=edgeSet.first().edge.first;
    indf=edgeSet.first().edge.second;

    // erase from edgeSet the 4 edges of the wing of the edge to be
    // flipped (the first one), i.e. the edges of the faces f and
    // f->neighbor(indf) that are distinct from the edge to be flipped

    ni = f->neighbor(indf);
    indn=mirrorIndex(f,indf);
    edgeSet.remove(PositionedEdge(Edge(f,indf)));
    e[0]= Edge(f,cw(indf));
    e[1]= Edge(f,ccw(indf));
    e[2]= Edge(ni,cw(indn));
    e[3]= Edge(ni,ccw(indn));

    for(i=0;i<4;i++) {
      edgeSet.remove(canonicalEdge(e[i].first,e[i].second));
    }

    // here is the flip
    flip(f, indf);

    //insert in edgeSet the 4 edges of the wing of the edge that
    //have been flipped
    e[0]= Edge(f,indf);
    e[1]= Edge(f,cw(indf));
    e[2]= Edge(ni,indn);
    e[3]= Edge(ni,cw(indn));

    for(i=0;i<4;i++) {
      if (isFlippable(e[i].first,e[i].second)) {
        edgeSet.add(canonicalEdge(e[i].first,e[i].second));
      }
    }
  }
}

/**
 * Decision of the local optimization procedure of section [LAWS1977].3.1.5, with the circle
 * criterion of section [LAWS1977].3.1.2: the edge is flipped when the vertex at one of its sides is
 * inside of the circle of the triangle at the other one. It is the InCircle test of section
 * [GUIB1985].8, with the determinant of its lemma 8.1.
 *
 * As section [LAWS1977].3.1.5 explains, with that circle it is not necessary to test that the
 * quadrilateral is convex. The constrained edges are never flipped: they are locally optimal by
 * default (section [LEE1986].2, and also section [SHEW2002].3.1).
 *
 * From lemma 2 of section [LEE1986].2, the flip increases the smallest angle of the two triangles,
 * so the circle criterion and the one of the maximum smallest angle are equivalent.
 */
BOOLEAN
_ConstrainedDelaunayTriangulation2::
isFlippable(FaceHandle f, int i, BOOLEAN perturb) const
  // determines if edge (f,i) can be flipped
{
  FaceHandle ni = f->neighbor(i);
  if (isInfinite(f) || isInfinite(ni)) return FALSE;
  if (f->isConstrained(i)) return FALSE;
  return (sideOfOrientedCircle(ni, f->vertex(i)->point(), perturb)
                                        == ON_POSITIVE_SIDE);
}

/**
 * Replaces an edge by the other diagonal of its quadrilateral (figure [GUIB1985].26), and keeps the
 * constraints of the four edges around it.
 */
void
_ConstrainedDelaunayTriangulation2::
flip (FaceHandle f, int i)
{
  FaceHandle g = f->neighbor(i);
  int j = mirrorIndex(f,i);

  // save wings neighbors to be able to restore constraint status
  FaceHandle f1 = f->neighbor(cw(i));
  int i1 = mirrorIndex(f,cw(i));
  FaceHandle f2 = f->neighbor(ccw(i));
  int i2 = mirrorIndex(f,ccw(i));
  FaceHandle f3 = g->neighbor(cw(j));
  int i3 = mirrorIndex(g,cw(j));
  FaceHandle f4 = g->neighbor(ccw(j));
  int i4 = mirrorIndex(g,ccw(j));

  // The following precondition prevents the test suit
  // of triangulation to work on constrained Delaunay triangulation
  dataStructure.flip(f, i);

  // restore constraint status
  f->setConstraint(f->index(g), FALSE);
  g->setConstraint(g->index(f), FALSE);
  f1->neighbor(i1)->setConstraint(mirrorIndex(f1,i1),
                                   f1->isConstrained(i1));
  f2->neighbor(i2)->setConstraint(mirrorIndex(f2,i2),
                                   f2->isConstrained(i2));
  f3->neighbor(i3)->setConstraint(mirrorIndex(f3,i3),
                                   f3->isConstrained(i3));
  f4->neighbor(i4)->setConstraint(mirrorIndex(f4,i4),
                                   f4->isConstrained(i4));
  return;
}

/**
 * Restores the Delaunay property after the insertion of a vertex, following the incremental
 * algorithm of section [GUIB1985].10.1. The edges that are opposite to the new vertex X = `va` are
 * the "suspect" ones. Each of them is tested, and when one is flipped, the two edges behind it
 * become suspect (figure [GUIB1985].26). Once there are no suspect edges left, all the edges pass
 * the circle test (lemma 10.4 of section [GUIB1985].10.1).
 *
 * It is equivalent to the loop of the procedure InsertSite of section [GUIB1985].10.2, with
 * recursion instead of a traversal of the chain of suspect edges. Section [LEE1986].2 describes the
 * same process with the local optimization procedure: it is repeated on the new quadrilaterals
 * until all the edges are locally optimal.
 */
void
_ConstrainedDelaunayTriangulation2::
flipAround(VertexHandle va)
  // makes the triangles incident to vertex va Delaunay using flips
{
  if (dimension() <= 1) return;
  FaceHandle f=va->face();
  FaceHandle next = NULL;
  FaceHandle start(f);
  int i;
  do {
    i = f->index(va); // FRAGILE : DIM 1
    next = f->neighbor(ccw(i));  // turns ccw around a
    flipSuspectEdge(f,i);
    f=next;
  } while(next != start);
}

/** The same as `flipSuspectEdge`, with a stack of suspect edges for the deep recursions. */
void
_ConstrainedDelaunayTriangulation2::
flipSuspectEdgesWithStack(FaceHandle f , int i)
{
  ArrayDeque<Edge> edges;
  const VertexHandle vp = f->vertex(i);
  edges.push(Edge(f,i));

  while(! edges.isEmpty()){
    const Edge e = edges.peekFirst();
    f = e.first;
    i = e.second;

    FaceHandle ni = f->neighbor(i);
    flip(f,i);
    if ( !isFlippable(f,i) ) edges.pop();

    i = ni->index(vp);
    if ( isFlippable(ni,i) ) edges.push( Edge(ni,i) );
  }
}

/**
 * Tests a suspect edge of section [GUIB1985].10.1. The edge is the one opposite to the new vertex
 * in the face f. After a flip, the two recursive calls are the edges that become suspect.
 */
void
_ConstrainedDelaunayTriangulation2::
flipSuspectEdge(FaceHandle f,int i, int depth)
{
  if (!isFlippable(f,i)) return;
  int maxDepth = 100;
  if(depth==maxDepth){
    flipSuspectEdgesWithStack(f,i);
    return;
  }

  FaceHandle ni = f->neighbor(i);
  flip(f, i); // flip for constrained triangulations
  flipSuspectEdge(f,i, depth+1);
  i = ni->index(f->vertex(i));
  flipSuspectEdge(ni,i, depth+1);
}

/**
 * Whether a face has to be removed when p is inserted. For the infinite faces, it is the version
 * for two dimensions of section [DEVI2011].4.2: the open half-plane outside of the edge of the
 * convex hull, and also the points on that edge, without its ends.
 */
BOOLEAN
_ConstrainedDelaunayTriangulation2::
testConflict(const Point& p, FaceHandle fh) const
  // true if point P lies inside the circle circumscribing face fh
{
  // return true  if P is inside the circumcircle of fh
  // if fh is infinite, return true when p is in the positive
  // halfspace or on the boundary and in the  finite edge of fh
  _OrientedSide os = sideOfOrientedCircle(fh,p,TRUE);
  if (os == ON_POSITIVE_SIDE) return TRUE;

  if (os == ON_ORIENTED_BOUNDARY && isInfinite(fh)) {
    int i = fh->index(infiniteVertex());
    return collinearBetween(fh->vertex(cw(i))->point(), p,
                            fh->vertex(ccw(i))->point() );
  }

  return FALSE;
}

_ConstrainedDelaunayTriangulation2::VertexHandle
_ConstrainedDelaunayTriangulation2::
virtualInsert(const Point & a, FaceHandle start)
  // virtual version of the insertion
{
  return insert(a,start);
}

_ConstrainedDelaunayTriangulation2::VertexHandle
_ConstrainedDelaunayTriangulation2::
virtualInsert(const Point& a,
              LocateType lt,
              FaceHandle loc,
              int li )
// virtual version of insert
{
  return insert(a,lt,loc,li);
}

_ConstrainedDelaunayTriangulation2::VertexHandle
_ConstrainedDelaunayTriangulation2::
insert(const Point & a, FaceHandle start)
 // inserts a in the triangulation
// constrained edges are updated
// Delaunay property is restored
{
  VertexHandle va= _ConstrainedTriangulation2::insert(a, start);
  flipAround(va);
  return va;
}

_ConstrainedDelaunayTriangulation2::VertexHandle
_ConstrainedDelaunayTriangulation2::
insert(const Point& a, LocateType lt, FaceHandle loc, int li)
// insert a point p, whose localization is known (lt, f, i)
// constrained edges are updated
// Delaunay property is restored
{
  VertexHandle va= _ConstrainedTriangulation2::insert(a,lt,loc,li);
  flipAround(va);
  return va;
}

/**
 * Adds to the one of `_ConstrainedTriangulation2` the flips that make Delaunay the two cavities at
 * the sides of a new constraint. All the other triangles remain constrained Delaunay (section
 * [SHEW2015].3), so only the new edges have to be tested. The cavities may begin with any
 * triangulation, because the flips end in the Delaunay one (lemmas 3 and 4 of section [LEE1986].2).
 */
void
_ConstrainedDelaunayTriangulation2::
triangulateHole(ListFaces& intersectedFaces,
                ListEdges& conflictBoundaryAb,
                ListEdges& conflictBoundaryBa)
{
  ListEdges newEdges;
  _ConstrainedTriangulation2::triangulateHole(intersectedFaces,
                                              conflictBoundaryAb,
                                              conflictBoundaryBa,
                                              newEdges);
  optimizeLocally(newEdges);
  return;
}

void
_ConstrainedDelaunayTriangulation2::
remove(VertexHandle v)
  // remove a vertex and updates the constrained edges of the new faces
  // precondition : there is no incident constraints
{
  if  (dimension() <= 1)    _ConstrainedTriangulation2::remove(v);
  else  remove2D(v);
  return;
}

/**
 * Deletion of a vertex without incident constraints, as described in section [DEVI1999].2: the
 * triangles incident to it are removed, and the hole is triangulated with the method of section
 * [DEVI1999].4.1 (see `_DelaunayHoleFiller`). The article only considers triangulations without
 * constraints. Here they can only be in the boundary of the hole, and they are copied to the new
 * faces from the ones outside of it.
 */
void
_ConstrainedDelaunayTriangulation2::
remove2D(VertexHandle v)
{
 if (testDimDown(v)) {  dataStructure.removeDimDown(v);  }
  else {
    ListEdges hole;
    _DelaunayHoleFiller holeFiller(*this);
    holeFiller.makeHole(v, hole);
    holeFiller.fillHole(hole);
    updateConstraints(hole);
    deleteVertex(v);
  }
  return;
}
