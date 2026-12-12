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

#ifndef CGAL_CONSTRAINED_DELAUNAY_TRIANGULATION_2_H
#define CGAL_CONSTRAINED_DELAUNAY_TRIANGULATION_2_H

#include "java/util/ArrayDeque.h"
#include "java/util/ArrayList.txx"
#include "java/util/TreeSet.txx"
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
template <class Tds>
class _ConstrainedDelaunayTriangulation2
  : public  _ConstrainedTriangulation2<Tds>
{
public:
  using Base = _ConstrainedTriangulation2<Tds>;
  using Ctr = Base;

  using typename Ctr::VertexHandle;
  using typename Ctr::FaceHandle;
  using typename Ctr::Edge;
  using typename Ctr::LocateType;

  using typename Ctr::ListEdges;
  using typename Ctr::ListFaces;

  // type aliases (aka type defs)
  using typename Ctr::Point;

  using Ctr::dimension;
  using Ctr::cw;
  using Ctr::ccw;
  using Ctr::infiniteVertex;
  using Ctr::sideOfOrientedCircle;
  using Ctr::isInfinite;
  using Ctr::collinearBetween;
  // The next using statement makes trouble for VC++ with the version
  // of the method that is templated with PointIterator
  // VC++ cannot disambiguate between this method and the method of the base class
  // using Ctr::insertConstraint;
  using Ctr::locate;
  using Ctr::testDimDown;
  using Ctr::updateConstraints;
  using Ctr::deleteVertex;
  using Ctr::mirrorIndex;

  _ConstrainedDelaunayTriangulation2() { }

  ~_ConstrainedDelaunayTriangulation2() override {}

  // FLIPS
  bool isFlippable(FaceHandle f, int i, bool perturb = true) const;
  void flip(FaceHandle f, int i);
  void flipAround(VertexHandle va);
  void flipSuspectEdgesWithStack(FaceHandle f,int i);
  void flipSuspectEdge(FaceHandle f,int i, int depth=0);

  bool testConflict(const Point& p, FaceHandle fh) const;

  // INSERTION-REMOVAL
  VertexHandle insert(const Point & a, FaceHandle start = FaceHandle());
  VertexHandle insert(const Point& p,
                      LocateType lt,
                      FaceHandle loc, int li );

  void remove(VertexHandle v);

  void insertConstraint(VertexHandle va, VertexHandle  vb)
  {
    (static_cast<Ctr*>(this))->insertConstraint(va,vb);
  }

protected:
  VertexHandle virtualInsert(const Point & a,
                             FaceHandle start = FaceHandle()) override;
  VertexHandle virtualInsert(const Point& a,
                             LocateType lt,
                             FaceHandle loc,
                             int li ) override;
  void remove2D(VertexHandle v );
  void triangulateHole(ListFaces& intersectedFaces,
                       ListEdges& conflictBoundaryAb,
                       ListEdges& conflictBoundaryBa) override;

public:
  // MESHING
  // suppressed meshing functions from here

public:

  /**
   * First part of the Bowyer-Watson algorithm for constrained triangulations, from section
   * [SHEW2002].3.1. Adds to `faces` the ones in conflict with p, and to `boundary` the edges of the
   * boundary of the hole that they form, seen from the outside. `starHole` is the second part.
   */
  void
  getConflictsAndBoundary(const Point& p,
                          ListFaces& faces,
                          ListEdges& boundary,
                          FaceHandle start = FaceHandle()) const {
    int li;
    LocateType lt;
    FaceHandle fh = locate(p,lt,li, start);
    switch(lt) {
    case Ctr::OUTSIDE_AFFINE_HULL:
    case Ctr::VERTEX:
      return;
    case Ctr::FACE:
    case Ctr::EDGE:
    case Ctr::OUTSIDE_CONVEX_HULL:
      faces.add(fh);
      propagateConflicts(p,fh,0,faces,boundary);
      propagateConflicts(p,fh,1,faces,boundary);
      propagateConflicts(p,fh,2,faces,boundary);
    }
  }

public:
// made  public for the need of mesh2
// but not documented
  /** The same as `propagateConflicts`, with a stack for the deep recursions. */
  void
  nonRecursivePropagateConflicts (const Point  &p,
                                     FaceHandle fh,
                                     int i,
                                     ListFaces& faces,
                                     ListEdges& boundary)  const
  {
    java::ArrayDeque<Edge> stack;
    stack.push(Edge(fh, i));
    while(!stack.isEmpty()) {
      const Edge edge = stack.pop();
      const FaceHandle fh = edge.first;
      const int i = edge.second;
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

  /**
   * Continues the search of the triangles whose circle contains the point through the edge (fh,i).
   * It does not cross the constrained edges: "a new vertex cannot cause a triangle to be deleted if
   * a subsegment occludes the visibility between the vertex and the triangle" (section
   * [SHEW2002].3.1).
   */
  void
  propagateConflicts (const Point  &p,
                      FaceHandle fh,
                      int i,
                      ListFaces& faces,
                      ListEdges& boundary,
                      int depth=0)  const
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

private:
  /**
   * Edge with the positions of its ends when it was created, that give its place among the edges to
   * be flipped. The order is an implementation detail: section [LAWS1977].3.2.1 ends with any.
   */
  class PositionedEdge {
  public:
    Edge edge;
    Point first;
    Point second;

    PositionedEdge() { }

    explicit PositionedEdge(const Edge& e)
      : edge(e)
      , first(e.first->vertex(ccw(e.second))->point())
      , second(e.first->vertex(cw(e.second))->point())
    { }

    int compareTo(const PositionedEdge& other) const
    {
      const int order = _PlanarPredicates::compareXY(first, other.first);
      return order != 0 ? order : _PlanarPredicates::compareXY(second, other.second);
    }
  };

  // The edge as seen from one of its two faces, always the same one.
  PositionedEdge canonicalEdge(FaceHandle f, int i) const
  {
    const PositionedEdge e(Edge(f, i));
    const PositionedEdge mirrored(Edge(f->neighbor(i), mirrorIndex(f, i)));
    return e.compareTo(mirrored) < 0 ? e : mirrored;
  }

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
 optimizeLocally(ListEdges & edges) {
  // makes the triangulation Delaunay by flipping
  // List edges contains an initial list of edges to be flipped
  // Precondition : the output triangulation is Delaunay if the list
  // edges contains all edges of the input triangulation that need to be
  // flipped (plus possibly others)
  int i, indf, indn;
  FaceHandle ni, f;

  java::TreeSet<PositionedEdge> edgeSet;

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
};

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
template < class Tds >
bool
_ConstrainedDelaunayTriangulation2<Tds>::
isFlippable(FaceHandle f, int i, bool perturb /* = true */) const
  // determines if edge (f,i) can be flipped
{
  FaceHandle ni = f->neighbor(i);
  if (isInfinite(f) || isInfinite(ni)) return false;
  if (f->isConstrained(i)) return false;
  return (sideOfOrientedCircle(ni, f->vertex(i)->point(), perturb)
                                        == ON_POSITIVE_SIDE);
}

/**
 * Replaces an edge by the other diagonal of its quadrilateral (figure [GUIB1985].26), and keeps the
 * constraints of the four edges around it.
 */
template < class Tds >
void
_ConstrainedDelaunayTriangulation2<Tds>::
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
  this->dataStructure.flip(f, i);

  // restore constraint status
  f->setConstraint(f->index(g), false);
  g->setConstraint(g->index(f), false);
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
template < class Tds >
void
_ConstrainedDelaunayTriangulation2<Tds>::
flipAround(VertexHandle va)
  // makes the triangles incident to vertex va Delaunay using flips
{
  if (dimension() <= 1) return;
  FaceHandle f=va->face();
  FaceHandle next;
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
template < class Tds >
void
_ConstrainedDelaunayTriangulation2<Tds>::
flipSuspectEdgesWithStack(FaceHandle f , int i)
{
  java::ArrayDeque<Edge> edges;
  const VertexHandle& vp = f->vertex(i);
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
template < class Tds >
void
_ConstrainedDelaunayTriangulation2<Tds>::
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
template < class Tds >
inline bool
_ConstrainedDelaunayTriangulation2<Tds>::
testConflict(const Point& p, FaceHandle fh) const
  // true if point P lies inside the circle circumscribing face fh
{
  // return true  if P is inside the circumcircle of fh
  // if fh is infinite, return true when p is in the positive
  // halfspace or on the boundary and in the  finite edge of fh
  _OrientedSide os = sideOfOrientedCircle(fh,p,true);
  if (os == ON_POSITIVE_SIDE) return true;

  if (os == ON_ORIENTED_BOUNDARY && isInfinite(fh)) {
    int i = fh->index(infiniteVertex());
    return collinearBetween(fh->vertex(cw(i))->point(), p,
                            fh->vertex(ccw(i))->point() );
  }

  return false;
}

template < class Tds >
inline
typename _ConstrainedDelaunayTriangulation2<Tds>::VertexHandle
_ConstrainedDelaunayTriangulation2<Tds>::
virtualInsert(const Point & a, FaceHandle start)
  // virtual version of the insertion
{
  return insert(a,start);
}

template < class Tds >
inline
typename _ConstrainedDelaunayTriangulation2<Tds>::VertexHandle
_ConstrainedDelaunayTriangulation2<Tds>::
virtualInsert(const Point& a,
              LocateType lt,
              FaceHandle loc,
              int li )
// virtual version of insert
{
  return insert(a,lt,loc,li);
}

template < class Tds >
inline
typename _ConstrainedDelaunayTriangulation2<Tds>::VertexHandle
_ConstrainedDelaunayTriangulation2<Tds>::
insert(const Point & a, FaceHandle start)
 // inserts a in the triangulation
// constrained edges are updated
// Delaunay property is restored
{
  VertexHandle va= Ctr::insert(a, start);
  flipAround(va);
  return va;
}

template < class Tds >
typename _ConstrainedDelaunayTriangulation2<Tds>::VertexHandle
_ConstrainedDelaunayTriangulation2<Tds>::
insert(const Point& a, LocateType lt, FaceHandle loc, int li)
// insert a point p, whose localization is known (lt, f, i)
// constrained edges are updated
// Delaunay property is restored
{
  VertexHandle va= Ctr::insert(a,lt,loc,li);
  flipAround(va);
  return va;
}

/**
 * Adds to the one of `_ConstrainedTriangulation2` the flips that make Delaunay the two cavities at
 * the sides of a new constraint. All the other triangles remain constrained Delaunay (section
 * [SHEW2015].3), so only the new edges have to be tested. The cavities may begin with any
 * triangulation, because the flips end in the Delaunay one (lemmas 3 and 4 of section [LEE1986].2).
 */
template < class Tds >
void
_ConstrainedDelaunayTriangulation2<Tds>::
triangulateHole(ListFaces& intersectedFaces,
                ListEdges& conflictBoundaryAb,
                ListEdges& conflictBoundaryBa)
{
  ListEdges newEdges;
  Ctr::triangulateHole(intersectedFaces,
                       conflictBoundaryAb,
                       conflictBoundaryBa,
                       newEdges);
  optimizeLocally(newEdges);
  return;
}

template < class Tds >
inline void
_ConstrainedDelaunayTriangulation2<Tds>::
remove(VertexHandle v)
  // remove a vertex and updates the constrained edges of the new faces
  // precondition : there is no incident constraints
{
  if  (dimension() <= 1)    Ctr::remove(v);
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
template < class Tds >
void
_ConstrainedDelaunayTriangulation2<Tds>::
remove2D(VertexHandle v)
{
 if (testDimDown(v)) {  this->dataStructure.removeDimDown(v);  }
  else {
    ListEdges hole;
    _DelaunayHoleFiller<_ConstrainedDelaunayTriangulation2> holeFiller(*this);
    holeFiller.makeHole(v, hole);
    holeFiller.fillHole(hole);
    updateConstraints(hole);
    deleteVertex(v);
  }
  return;
}

#endif // CGAL_CONSTRAINED_DELAUNAY_TRIANGULATION_2_H
