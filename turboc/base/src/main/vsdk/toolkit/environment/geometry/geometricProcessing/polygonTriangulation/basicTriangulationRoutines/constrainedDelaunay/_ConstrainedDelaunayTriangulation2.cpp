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
                        FaceHandle startRef) const {
  int li;
  LocateType lt;
  /// ARENA: face of the `_CompactContainer` of the triangulation; valid until it is erased.
  FaceHandle fhRef = locate(p,lt,li, startRef);
  switch(lt) {
  case _Triangulation2::OUTSIDE_AFFINE_HULL:
  case _Triangulation2::VERTEX:
    return;
  case _Triangulation2::FACE:
  case _Triangulation2::EDGE:
  case _Triangulation2::OUTSIDE_CONVEX_HULL:
    faces.add(fhRef);
    propagateConflicts(p,fhRef,0,faces,boundary);
    propagateConflicts(p,fhRef,1,faces,boundary);
    propagateConflicts(p,fhRef,2,faces,boundary);
  }
}

void
_ConstrainedDelaunayTriangulation2::
nonRecursivePropagateConflicts(const Point  &p,
                               FaceHandle fhRef,
                               int i,
                               ListFaces& faces,
                               ListEdges& boundary)  const
{
  ArrayDeque<Edge> stack;
  stack.push(Edge(fhRef, i));
  while(!stack.isEmpty()) {
    const Edge edge = stack.pop();
    fhRef = edge.getFirst();
    i = edge.getSecond();
    /// ARENA: face of the `_CompactContainer` of the triangulation; valid until it is erased.
    const FaceHandle fnRef = fhRef->neighbor(i);
    if ( fhRef->isConstrained(i) || ! testConflict(p,fnRef)) {
      boundary.add(Edge(fnRef, fnRef->index(fhRef)));
    } else {
      faces.add(fnRef);
      int j = fnRef->index(fhRef);
      stack.push(Edge(fnRef, cw(j)));
      stack.push(Edge(fnRef,ccw(j)));
    }
  }
}

void
_ConstrainedDelaunayTriangulation2::
propagateConflicts(const Point  &p,
                    FaceHandle fhRef,
                    int i,
                    ListFaces& faces,
                    ListEdges& boundary,
                    int depth)  const
{
  if ( depth==100) {
    nonRecursivePropagateConflicts(p,fhRef,i,faces,boundary);
    return;
  }
  /// ARENA: face of the `_CompactContainer` of the triangulation; valid until it is erased.
  FaceHandle fnRef = fhRef->neighbor(i);

  if ( fhRef->isConstrained(i) || ! testConflict(p,fnRef)) {
    boundary.add(Edge(fnRef, fnRef->index(fhRef)));
  } else {
    faces.add(fnRef);
    int j = fnRef->index(fhRef);
    propagateConflicts(p,fnRef,ccw(j),faces,boundary,depth+1);
    propagateConflicts(p,fnRef,cw(j),faces,boundary,depth+1);
  }
}

_ConstrainedDelaunayTriangulation2::PositionedEdge
_ConstrainedDelaunayTriangulation2::
canonicalEdge(FaceHandle fRef, int i) const
{
  const Edge edge(fRef, i);
  const Edge mirroredEdge(fRef->neighbor(i), mirrorIndex(fRef, i));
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
  /// ARENA: `niRef`, `fRef`: face of the `_CompactContainer` of the triangulation; valid until it
  /// is erased.
  FaceHandle niRef = NULL, fRef = NULL;

  TreeSet<_ConstrainedDelaunayTriangulation2::PositionedEdge> edgeSet;

  Edge e[4];

  // initialization of the set of edges to be flip
  for (long k = 0; k < edges.size(); ++k) {
    fRef=edges.get(k).getFirst();
    i=edges.get(k).getSecond();
    if (isFlippable(fRef,i)) {
      edgeSet.add(canonicalEdge(fRef,i));
    }
  }

  // flip edges and updates the set of edges to be flipped
  while (!edgeSet.isEmpty()) {
    fRef=edgeSet.first().getEdge().getFirst();
    indf=edgeSet.first().getEdge().getSecond();

    // erase from edgeSet the 4 edges of the wing of the edge to be
    // flipped (the first one), i.e. the edges of the faces f and
    // f->neighbor(indf) that are distinct from the edge to be flipped

    niRef = fRef->neighbor(indf);
    indn=mirrorIndex(fRef,indf);
    edgeSet.remove(PositionedEdge(Edge(fRef,indf)));
    e[0]= Edge(fRef,cw(indf));
    e[1]= Edge(fRef,ccw(indf));
    e[2]= Edge(niRef,cw(indn));
    e[3]= Edge(niRef,ccw(indn));

    for(i=0;i<4;i++) {
      edgeSet.remove(canonicalEdge(e[i].getFirst(),e[i].getSecond()));
    }

    // here is the flip
    flip(fRef, indf);

    //insert in edgeSet the 4 edges of the wing of the edge that
    //have been flipped
    e[0]= Edge(fRef,indf);
    e[1]= Edge(fRef,cw(indf));
    e[2]= Edge(niRef,indn);
    e[3]= Edge(niRef,cw(indn));

    for(i=0;i<4;i++) {
      if (isFlippable(e[i].getFirst(),e[i].getSecond())) {
        edgeSet.add(canonicalEdge(e[i].getFirst(),e[i].getSecond()));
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
isFlippable(FaceHandle fRef, int i, BOOLEAN perturb) const
  // determines if edge (f,i) can be flipped
{
  /// ARENA: face of the `_CompactContainer` of the triangulation; valid until it is erased.
  FaceHandle niRef = fRef->neighbor(i);
  if (isInfinite(fRef) || isInfinite(niRef)) return FALSE;
  if (fRef->isConstrained(i)) return FALSE;
  return (sideOfOrientedCircle(niRef, fRef->vertex(i)->point(), perturb)
                                        == ON_POSITIVE_SIDE);
}

/**
 * Replaces an edge by the other diagonal of its quadrilateral (figure [GUIB1985].26), and keeps the
 * constraints of the four edges around it.
 */
void
_ConstrainedDelaunayTriangulation2::
flip (FaceHandle fRef, int i)
{
  /// ARENA: face of the `_CompactContainer` of the triangulation; valid until it is erased.
  FaceHandle gRef = fRef->neighbor(i);
  int j = mirrorIndex(fRef,i);

  // save wings neighbors to be able to restore constraint status
  /// ARENA: face of the `_CompactContainer` of the triangulation; valid until it is erased.
  FaceHandle f1Ref = fRef->neighbor(cw(i));
  int i1 = mirrorIndex(fRef,cw(i));
  /// ARENA: face of the `_CompactContainer` of the triangulation; valid until it is erased.
  FaceHandle f2Ref = fRef->neighbor(ccw(i));
  int i2 = mirrorIndex(fRef,ccw(i));
  /// ARENA: face of the `_CompactContainer` of the triangulation; valid until it is erased.
  FaceHandle f3Ref = gRef->neighbor(cw(j));
  int i3 = mirrorIndex(gRef,cw(j));
  /// ARENA: face of the `_CompactContainer` of the triangulation; valid until it is erased.
  FaceHandle f4Ref = gRef->neighbor(ccw(j));
  int i4 = mirrorIndex(gRef,ccw(j));

  // The following precondition prevents the test suit
  // of triangulation to work on constrained Delaunay triangulation
  dataStructure.flip(fRef, i);

  // restore constraint status
  fRef->setConstraint(fRef->index(gRef), FALSE);
  gRef->setConstraint(gRef->index(fRef), FALSE);
  f1Ref->neighbor(i1)->setConstraint(mirrorIndex(f1Ref,i1),
                                   f1Ref->isConstrained(i1));
  f2Ref->neighbor(i2)->setConstraint(mirrorIndex(f2Ref,i2),
                                   f2Ref->isConstrained(i2));
  f3Ref->neighbor(i3)->setConstraint(mirrorIndex(f3Ref,i3),
                                   f3Ref->isConstrained(i3));
  f4Ref->neighbor(i4)->setConstraint(mirrorIndex(f4Ref,i4),
                                   f4Ref->isConstrained(i4));
  return;
}

/**
 * Restores the Delaunay property after the insertion of a vertex, following the incremental
 * algorithm of section [GUIB1985].10.1. The edges that are opposite to the new vertex X = `vaRef` are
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
flipAround(VertexHandle vaRef)
  // makes the triangles incident to vertex va Delaunay using flips
{
  if (dimension() <= 1) return;
  /// ARENA: face of the `_CompactContainer` of the triangulation; valid until it is erased.
  FaceHandle fRef=vaRef->face();
  /// ARENA: face of the `_CompactContainer` of the triangulation; valid until it is erased.
  FaceHandle nextRef = NULL;
  /// ARENA: face of the `_CompactContainer` of the triangulation; valid until it is erased.
  FaceHandle startRef(fRef);
  int i;
  do {
    i = fRef->index(vaRef); // FRAGILE : DIM 1
    nextRef = fRef->neighbor(ccw(i));  // turns ccw around a
    flipSuspectEdge(fRef,i);
    fRef=nextRef;
  } while(nextRef != startRef);
}

/** The same as `flipSuspectEdge`, with a stack of suspect edges for the deep recursions. */
void
_ConstrainedDelaunayTriangulation2::
flipSuspectEdgesWithStack(FaceHandle fRef , int i)
{
  ArrayDeque<Edge> edges;
  /// ARENA: vertex of the `_CompactContainer` of the triangulation; valid until it is erased.
  const VertexHandle vpRef = fRef->vertex(i);
  edges.push(Edge(fRef,i));

  while(! edges.isEmpty()){
    const Edge e = edges.peekFirst();
    fRef = e.getFirst();
    i = e.getSecond();

    /// ARENA: face of the `_CompactContainer` of the triangulation; valid until it is erased.
    FaceHandle niRef = fRef->neighbor(i);
    flip(fRef,i);
    if ( !isFlippable(fRef,i) ) edges.pop();

    i = niRef->index(vpRef);
    if ( isFlippable(niRef,i) ) edges.push( Edge(niRef,i) );
  }
}

/**
 * Tests a suspect edge of section [GUIB1985].10.1. The edge is the one opposite to the new vertex
 * in the face f. After a flip, the two recursive calls are the edges that become suspect.
 */
void
_ConstrainedDelaunayTriangulation2::
flipSuspectEdge(FaceHandle fRef,int i, int depth)
{
  if (!isFlippable(fRef,i)) return;
  int maxDepth = 100;
  if(depth==maxDepth){
    flipSuspectEdgesWithStack(fRef,i);
    return;
  }

  /// ARENA: face of the `_CompactContainer` of the triangulation; valid until it is erased.
  FaceHandle niRef = fRef->neighbor(i);
  flip(fRef, i); // flip for constrained triangulations
  flipSuspectEdge(fRef,i, depth+1);
  i = niRef->index(fRef->vertex(i));
  flipSuspectEdge(niRef,i, depth+1);
}

/**
 * Whether a face has to be removed when p is inserted. For the infinite faces, it is the version
 * for two dimensions of section [DEVI2011].4.2: the open half-plane outside of the edge of the
 * convex hull, and also the points on that edge, without its ends.
 */
BOOLEAN
_ConstrainedDelaunayTriangulation2::
testConflict(const Point& p, FaceHandle fhRef) const
  // true if point P lies inside the circle circumscribing face fh
{
  // return true  if P is inside the circumcircle of fh
  // if fh is infinite, return true when p is in the positive
  // halfspace or on the boundary and in the  finite edge of fh
  _OrientedSide os = sideOfOrientedCircle(fhRef,p,TRUE);
  if (os == ON_POSITIVE_SIDE) return TRUE;

  if (os == ON_ORIENTED_BOUNDARY && isInfinite(fhRef)) {
    int i = fhRef->index(infiniteVertex());
    return collinearBetween(fhRef->vertex(cw(i))->point(), p,
                            fhRef->vertex(ccw(i))->point() );
  }

  return FALSE;
}

_ConstrainedDelaunayTriangulation2::VertexHandle
_ConstrainedDelaunayTriangulation2::
virtualInsert(const Point & a, FaceHandle startRef)
  // virtual version of the insertion
{
  return insert(a,startRef);
}

_ConstrainedDelaunayTriangulation2::VertexHandle
_ConstrainedDelaunayTriangulation2::
virtualInsert(const Point& a,
              LocateType lt,
              FaceHandle locRef,
              int li )
// virtual version of insert
{
  return insert(a,lt,locRef,li);
}

_ConstrainedDelaunayTriangulation2::VertexHandle
_ConstrainedDelaunayTriangulation2::
insert(const Point & a, FaceHandle startRef)
 // inserts a in the triangulation
// constrained edges are updated
// Delaunay property is restored
{
  /// ARENA: vertex of the `_CompactContainer` of the triangulation; valid until it is erased.
  VertexHandle vaRef= _ConstrainedTriangulation2::insert(a, startRef);
  flipAround(vaRef);
  return vaRef;
}

_ConstrainedDelaunayTriangulation2::VertexHandle
_ConstrainedDelaunayTriangulation2::
insert(const Point& a, LocateType lt, FaceHandle locRef, int li)
// insert a point p, whose localization is known (lt, f, i)
// constrained edges are updated
// Delaunay property is restored
{
  /// ARENA: vertex of the `_CompactContainer` of the triangulation; valid until it is erased.
  VertexHandle vaRef= _ConstrainedTriangulation2::insert(a,lt,locRef,li);
  flipAround(vaRef);
  return vaRef;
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
remove(VertexHandle vRef)
  // remove a vertex and updates the constrained edges of the new faces
  // precondition : there is no incident constraints
{
  if  (dimension() <= 1)    _ConstrainedTriangulation2::remove(vRef);
  else  remove2D(vRef);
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
remove2D(VertexHandle vRef)
{
 if (testDimDown(vRef)) {  dataStructure.removeDimDown(vRef);  }
  else {
    ListEdges hole;
    _DelaunayHoleFiller holeFiller(*this);
    holeFiller.makeHole(vRef, hole);
    holeFiller.fillHole(hole);
    updateConstraints(hole);
    deleteVertex(vRef);
  }
  return;
}
