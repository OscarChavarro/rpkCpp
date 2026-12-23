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
// [BOIS2002] Boissonnat, J.-D. et al. "Triangulations in CGAL". Computational
//     Geometry 22(1-3), 2002, pp. 5-19.
// [DEVI2011] Devillers, O. and Teillaud, M. "Perturbations for Delaunay and
//     weighted Delaunay 3D triangulations". Computational Geometry 44(3), 2011,
//     pp. 160-168.

#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/constrainedDelaunay/_Triangulation2.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/planar/_PlanarConstructions.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/planar/_PlanarPredicates.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/pointLocation/_PointLocator.h"

// CONSTRUCTORS
_Triangulation2::
_Triangulation2()
  : dataStructure()
{
  infiniteVertexHandle = dataStructure.insertFirst();
}

_Triangulation2::VertexHandle
_Triangulation2::
infiniteVertex() const
{
  return infiniteVertexHandle;
}

_Triangulation2::VertexHandle
_Triangulation2::
finiteVertex() const
{
  return (finiteVerticesBegin());
}

_Triangulation2::FaceHandle
_Triangulation2::
infiniteFace() const
{
  return infiniteVertex()->face();
}

_Triangulation2::InfiniteTester
_Triangulation2::
infiniteTester() const
{
  return InfiniteTester(this);
}

BOOLEAN
_Triangulation2::
isInfinite(FaceHandle f) const
{
  return f->hasVertex(infiniteVertex());
}

BOOLEAN
_Triangulation2::
isInfinite(VertexHandle v) const
{
  return v == infiniteVertex();
}

BOOLEAN
_Triangulation2::
isInfinite(FaceHandle f, int i) const
{
  return isInfinite(f->vertex(ccw(i))) ||
         isInfinite(f->vertex(cw(i)));
}

BOOLEAN
_Triangulation2::
isInfinite(const Edge& e) const
{
  return isInfinite(e.first,e.second);
}

BOOLEAN
_Triangulation2::
isInfinite(const AllEdgesIterator& ei) const
{
  return isInfinite(*ei);
}

BOOLEAN
_Triangulation2::
isEdge(VertexHandle va, VertexHandle vb, FaceHandle& fr, int & i) const
{
  return dataStructure.isEdge(va, vb, fr, i);
}

BOOLEAN
_Triangulation2::
includesEdge(VertexHandle va, VertexHandle vb,
             VertexHandle & vbb,
             FaceHandle& fr, int & i) const
// returns true if the line segment ab contains an edge e of t
// incident to a, false otherwise
// if true, vbb becomes the vertex of e distinct from a
// fr is the face incident to e and e=(fr,i)
// fr is on the right side of a->b
{
  VertexHandle v = NULL;
  _Orientation orient;
  int indv;
  EdgeCirculator ec = incidentEdges(va), done(ec);
  if (!ec.isEmpty()) {
    do {
      //find the index of the other vertex of *ec
      indv = 3 - ((*ec).first)->index(va) - (*ec).second ;
      v = ((*ec).first)->vertex(indv);
      if (!isInfinite(v)) {
        if (v==vb) {
          vbb = vb;
          fr=(*ec).first;
          i= (*ec).second;
          return TRUE;
        }
        else {
          orient = orientation(va->point(),
                               vb->point(),
                               v->point());
          if((orient==COLLINEAR) &&
             (collinearBetween (va->point(),
                                 v->point(),
                                 vb->point()))) {
            vbb = v;
            fr=(*ec).first;
            i= (*ec).second;
            return TRUE;
          }
        }
      }
    } while (++ec != done);
  }
  return FALSE;
}

const _Triangulation2::Point&
_Triangulation2::
point(FaceHandle f, int i) const
{
  return f->vertex(i)->point();
}

_PlanarSegment
_Triangulation2::
segment(const Edge& e) const
{
  return _PlanarSegment(e.first->vertex(ccw(e.second))->point(),
                        e.first->vertex( cw(e.second))->point());
}

_PlanarTriangle
_Triangulation2::
triangle(FaceHandle f) const
{
  return _PlanarTriangle(f->vertex(0)->point(),
                         f->vertex(1)->point(),
                         f->vertex(2)->point());
}

_Triangulation2::VertexHandle
_Triangulation2::
insertFirst(const Point& p)
{
  VertexHandle v = dataStructure.insertSecond();
  v->setPoint(p);
  return v;
}

_Triangulation2::VertexHandle
_Triangulation2::
insertSecond(const Point& p)
{
   VertexHandle v = dataStructure.insertDimUp(infiniteVertex(), TRUE);
   v->setPoint(p);
   return v;
}

/** Second case of `insert`: the two faces of the edge are split in two. */
_Triangulation2::VertexHandle
_Triangulation2::
insertInEdge(const Point& p, FaceHandle f,int i)
{
  VertexHandle v = dataStructure.insertInEdge(f,i);
  v->setPoint(p);
  return v;
}

/** First case of `insert`: the face is split in three. */
_Triangulation2::VertexHandle
_Triangulation2::
insertInFace(const Point& p, FaceHandle f)
{
  VertexHandle v= dataStructure.insertInFace(f);
  v->setPoint(p);
  return v;
}

/** Third case of `insert`. The face is the infinite one that contains the point. */
_Triangulation2::VertexHandle
_Triangulation2::
insertOutsideConvexHull(const Point& p, FaceHandle f)
{
  VertexHandle v = NULL;
  if (dimension() == 1)
    v=insertOutsideConvexHull1(p, f);
  else
    v=insertOutsideConvexHull2(p, f);

  v->setPoint(p);
  return v;
}

_Triangulation2::VertexHandle
_Triangulation2::
insertOutsideConvexHull1(const Point& p, FaceHandle f)
{
  VertexHandle v=dataStructure.insertInEdge(f, 2);
  v->setPoint(p);
  return v;
}

/**
 * Links a point to the edges of the convex hull that it sees, as described in section
 * [BOIS2002].2.1 for the points outside of the hull. `ccwlist` and `cwlist` are the infinite faces
 * of those edges, at each side of `f`. The point is inserted in `f`, and then each one of the
 * others is joined to it with a flip.
 */
_Triangulation2::VertexHandle
_Triangulation2::
insertOutsideConvexHull2(const Point& p, FaceHandle f)
{
  int li = f->index(infiniteVertex());

  ArrayList<FaceHandle> ccwlist;
  ArrayList<FaceHandle> cwlist;

  FaceCirculator fc = incidentFaces(infiniteVertex(), f);
  BOOLEAN done = FALSE;
  while(! done) {
    fc--;
    li = fc->index(infiniteVertex());
    const Point& q = fc->vertex(ccw(li))->point();
    const Point& r = fc->vertex(cw(li))->point();
    if(orientation(p,q,r) == LEFT_TURN ) { ccwlist.add(fc); }
    else {done=TRUE;}
  }

  fc = incidentFaces(infiniteVertex(), f);
  done = FALSE;
  while(! done){
    fc++;
    li = fc->index(infiniteVertex());
    const Point& q = fc->vertex(ccw(li))->point();
    const Point& r = fc->vertex(cw(li))->point();
    if(orientation(p,q,r) == LEFT_TURN ) { cwlist.add(fc);}
    else {done=TRUE;}
  }

  VertexHandle v = dataStructure.insertInFace(f);
  v->setPoint(p);

  FaceHandle fh = NULL;
  long i;
  for(i = 0; i < ccwlist.size(); ++i) {
    fh = ccwlist.get(i);
    li = ccw(fh->index(infiniteVertex()));
    dataStructure.flip( fh, li);
  }

  for(i = 0; i < cwlist.size(); ++i) {
    fh = cwlist.get(i);
    li = cw(fh->index(infiniteVertex()));
    dataStructure.flip( fh, li);
  }

  //reset infiniteVertex()->face();
  fc = incidentFaces(v);
  while( ! isInfinite(fc)) { fc++;}
  infiniteVertex()->setFace(fc);

  return v;
}

/**
 * The point increases the dimension of the triangulation, that also exists for points that are
 * collinear (section [BOIS2002].3).
 */
_Triangulation2::VertexHandle
_Triangulation2::
insertOutsideAffineHull(const Point& p)
{
  BOOLEAN conform = FALSE;
  if (dimension() == 1) {
    FaceHandle f = (*finiteEdgesBegin()).first;
    _Orientation orient = orientation( f->vertex(0)->point(),
                                      f->vertex(1)->point(),
                                      p);
    conform = ( orient == COUNTERCLOCKWISE);
  }
  VertexHandle v = dataStructure.insertDimUp( infiniteVertex(), conform);
  v->setPoint(p);
  return v;
}

/**
 * Insertion of a point, with the cases of section [BOIS2002].2.1: it is in a face, that is split in
 * three; it is on an edge, whose two faces are split in two; or it is outside of the convex hull,
 * and then it is linked to the edges that it sees. The result is any triangulation: the subclasses
 * restore their properties after it.
 */
_Triangulation2::VertexHandle
_Triangulation2::
insert(const Point& p, LocateType lt, FaceHandle loc, int li)
  // insert a point p, whose localization is known (lt, f, i)
{
  if(numberOfVertices() == 0) {
    return(insertFirst(p));
  }

  if(numberOfVertices() == 1) {
    if (lt == VERTEX) return finiteVertex();
    else return(insertSecond(p));
  }

  switch(lt) {
  case FACE:
    return insertInFace(p,loc);
  case EDGE:
    return insertInEdge(p,loc,li);
  case OUTSIDE_CONVEX_HULL:
    return insertOutsideConvexHull(p,loc);
  case OUTSIDE_AFFINE_HULL:
   return insertOutsideAffineHull(p);
  case VERTEX:
    return loc->vertex(li);
  }
   // locate step failed
  return (VertexHandle)NULL;
}

void
_Triangulation2::
removeFirst(VertexHandle v)
{
  dataStructure.removeSecond(v);
  return;
}

void
_Triangulation2::
removeSecond(VertexHandle v)
{
  dataStructure.removeDimDown(v);
  return;
}

void
_Triangulation2::
remove1D(VertexHandle v)
{
  dataStructure.remove1D(v);
}

BOOLEAN
_Triangulation2::
testDimDown(VertexHandle v) const
{
  //test the dimensionality of the resulting triangulation
  //upon removing of vertex v
  //it goes down to 1 iff
  // 1) any finite face is incident to v
  // 2) all vertices are collinear
  BOOLEAN dim1 = TRUE;
  FiniteFacesIterator fit = finiteFacesBegin();
  while (dim1==TRUE && fit != finiteFacesEnd()) {
    dim1 = dim1 && fit->hasVertex(v);
    fit++;
  }
  FaceCirculator fic = incidentFaces(v);
  while (isInfinite(fic)) {++fic;}
  FaceCirculator done(fic);
  FaceHandle start(fic); int iv = start->index(v);
  const Point& p = start->vertex(cw(iv))->point();
  const Point& q = start->vertex(ccw(iv))->point();
  while ( dim1 && ++fic != done) {
    iv = fic->index(v);
    if (fic->vertex(ccw(iv)) != infiniteVertex()) {
      dim1 = dim1 &&
             orientation(p, q, fic->vertex(ccw(iv))->point()) == COLLINEAR;
    }
  }
  return dim1;
}

_Triangulation2::FaceHandle
_Triangulation2::
createFace(FaceHandle f1, int i1,
           FaceHandle f2, int i2,
           FaceHandle f3, int i3)
{
  return dataStructure.createFace(f1, i1, f2, i2, f3, i3);
}

_Triangulation2::FaceHandle
_Triangulation2::
createFace(FaceHandle f1, int i1,
           FaceHandle f2, int i2)
{
  return dataStructure.createFace(f1, i1, f2, i2);
}

_Triangulation2::FaceHandle
_Triangulation2::
createFace(FaceHandle f, int i, VertexHandle v)
{
  return dataStructure.createFace(f, i, v);
}

_Triangulation2::FaceHandle
_Triangulation2::
createFace(VertexHandle v1, VertexHandle v2, VertexHandle v3)
{
  return dataStructure.createFace(v1, v2, v3);
}

void
_Triangulation2::
deleteFace(FaceHandle f)
{
  dataStructure.deleteFace(f);
}

void
_Triangulation2::
deleteVertex(VertexHandle v)
{
  dataStructure.deleteVertex(v);
}

_Triangulation2::FiniteFacesIterator
_Triangulation2::
finiteFacesBegin() const
{
  if ( dimension() < 2 )
    return finiteFacesEnd();
  return _FilterIterator<_CompactContainerIterator<_DelaunayMeshFaceBase2>,
                         _Triangulation2::InfiniteTester,
                         _DelaunayMeshFaceBase2>(allFacesEnd(), InfiniteTester(this), allFacesBegin());
}

_Triangulation2::FiniteFacesIterator
_Triangulation2::
finiteFacesEnd() const
{
  return _FilterIterator<_CompactContainerIterator<_DelaunayMeshFaceBase2>,
                         _Triangulation2::InfiniteTester,
                         _DelaunayMeshFaceBase2>(allFacesEnd(), InfiniteTester(this));
}

_Triangulation2::FiniteFaceHandles
_Triangulation2::
finiteFaceHandles() const
{
  return FiniteFaceHandles(FiniteFaceHandleIterator(finiteFacesBegin()),
                           FiniteFaceHandleIterator(finiteFacesEnd()));
}

_Triangulation2::FiniteVerticesIterator
_Triangulation2::
finiteVerticesBegin() const
{
  if ( numberOfVertices() <= 0 )
    return finiteVerticesEnd();
  return _FilterIterator<_CompactContainerIterator<_DelaunayMeshVertexBase2>,
                         _Triangulation2::InfiniteTester,
                         _DelaunayMeshVertexBase2>(allVerticesEnd(), InfiniteTester(this), allVerticesBegin());
}

_Triangulation2::FiniteVerticesIterator
_Triangulation2::
finiteVerticesEnd() const
{
  return _FilterIterator<_CompactContainerIterator<_DelaunayMeshVertexBase2>,
                         _Triangulation2::InfiniteTester,
                         _DelaunayMeshVertexBase2>(allVerticesEnd(), InfiniteTester(this));
}

_Triangulation2::FiniteEdgesIterator
_Triangulation2::
finiteEdgesBegin() const
{
  if ( dimension() < 1 )
    return finiteEdgesEnd();
  return FiniteEdgesIterator(allEdgesEnd(), infiniteTester(), allEdgesBegin());
}

_Triangulation2::FiniteEdgesIterator
_Triangulation2::
finiteEdgesEnd() const
{
  return FiniteEdgesIterator(allEdgesEnd(), infiniteTester());
}

_Triangulation2::FiniteEdges
_Triangulation2::
finiteEdges() const
{
  return FiniteEdges(finiteEdgesBegin(), finiteEdgesEnd());
}

_Triangulation2::AllFacesIterator
_Triangulation2::
allFacesBegin() const
{
  return dataStructure.facesBegin();
}
_Triangulation2::AllFacesIterator
_Triangulation2::
allFacesEnd() const
{
  return dataStructure.facesEnd();
}

_Triangulation2::AllFaceHandles
_Triangulation2::
allFaceHandles() const
{
  return dataStructure.faceHandles();
}

_Triangulation2::AllVerticesIterator
_Triangulation2::
allVerticesBegin() const
{
  return dataStructure.verticesBegin();
}

_Triangulation2::AllVerticesIterator
_Triangulation2::
allVerticesEnd() const
{
  return dataStructure.verticesEnd();
}

_Triangulation2::AllEdgesIterator
_Triangulation2::
allEdgesBegin() const
{
  return dataStructure.edgesBegin();
}

_Triangulation2::AllEdgesIterator
_Triangulation2::
allEdgesEnd() const
{
  return dataStructure.edgesEnd();
}

_Triangulation2::FaceCirculator
_Triangulation2::
incidentFaces(VertexHandle v, FaceHandle f) const
{
  return dataStructure.incidentFaces(v,f);
}

_Triangulation2::EdgeCirculator
_Triangulation2::
incidentEdges(VertexHandle v, FaceHandle f) const
{
  return dataStructure.incidentEdges(v,f);
}

int
_Triangulation2::
mirrorIndex(FaceHandle f, int i) const
{
  return dataStructure.mirrorIndex(f,i);
}

_Triangulation2::Edge
_Triangulation2::
mirrorEdge(const Edge e) const
{
  return dataStructure.mirrorEdge(e);
}

/**
 * Side of the circle through p0, p1 and p2 where p is, with an optional symbolic perturbation that
 * never answers that it is on the boundary. Four points of the same circle have more than one
 * Delaunay triangulation, and the perturbation chooses one of them in a coherent way.
 *
 * The perturbation is the version for two dimensions, mentioned in section [DEVI2011].5, of the
 * one of section [DEVI2011].3.2. The incircle test is an orientation of the points lifted to a
 * paraboloid, and a power of ε is added to the lifted coordinate of each point. The points do not
 * move, so the orientations of the triangles are not perturbed. The determinant is then a
 * polynomial in ε, and the answer is the sign of its first coefficient that is not null.
 *
 * The exponents follow the lexicographic order of the points (section [DEVI2011].3.3), so the
 * triangulation does not depend on the order of insertion. In a square grid, all of the diagonals
 * have the same direction (section [DEVI2011].5).
 *
 * The loop looks for that coefficient, from the largest point to the smallest one. The coefficient
 * of a point is the orientation of the other three.
 */
_OrientedSide
_Triangulation2::
sideOfOrientedCircle(const Point &p0, const Point &p1, const Point &p2,
                     const Point &p, BOOLEAN perturb) const
{
  // no reason for such precondition and it invalidates fast removal in Delaunay

  _OrientedSide os = ((_OrientedSide)(_PlanarPredicates::sideOfOrientedCircle(p0, p1, p2, p)));

  if ((os != ON_ORIENTED_BOUNDARY) || (! perturb))
    return os;

  // We are now in a degenerate case => we do a symbolic perturbation.

  // We sort the points lexicographically.
  const Point * points[4] = {&p0, &p1, &p2, &p};
  int i;
  for (i = 1; i < 4; ++i) {
    for (int j = i; j > 0 && compareXy(*points[j], *points[j-1]) == SMALLER; --j) {
      const Point * previous = points[j-1];
      points[j-1] = points[j];
      points[j] = previous;
    }
  }

  // We successively look whether the leading monomial, then 2nd monomial
  // of the determinant has non null coefficient.
  // 2 iterations are enough if p0p1p2 is positive: at most one of the
  // coefficients is null (section [DEVI2011].3.2)
  for (i=3; i>0; --i) {
    if (points[i] == &p)
      return ON_NEGATIVE_SIDE; // since p0 p1 p2 are non collinear
    // and "conceptually" positively oriented
    _Orientation o;
    if (points[i] == &p2 && (o = orientation(p0,p1,p)) != COLLINEAR )
      return _OrientedSide(o);
    if (points[i] == &p1 && (o = orientation(p0,p,p2)) != COLLINEAR )
      return _OrientedSide(o);
    if (points[i] == &p0 && (o = orientation(p,p1,p2)) != COLLINEAR )
      return _OrientedSide(o);
  }
  //no reason for such precondition and it invalidates fast removal in Delaunay
  return ON_NEGATIVE_SIDE;
}

/**
 * The same test for the circle of a face. The circle of an infinite face is the half-plane outside
 * of its edge of the convex hull: it is the version for two dimensions of the infinite cells of
 * section [DEVI2011].4.2.
 */
_OrientedSide
_Triangulation2::
sideOfOrientedCircle(FaceHandle f, const Point & p, BOOLEAN perturb) const
{
  if ( ! isInfinite(f) ) {
    return this->sideOfOrientedCircle(f->vertex(0)->point(),
                                         f->vertex(1)->point(),
                                         f->vertex(2)->point(),p, perturb);
  }

  int i = f->index(infiniteVertex());
  _Orientation o = orientation(f->vertex(ccw(i))->point(),
                              f->vertex(cw(i))->point(),
                              p);
  return (o == NEGATIVE) ? ON_NEGATIVE_SIDE :
                           (o == POSITIVE) ? ON_POSITIVE_SIDE :
                                             ON_ORIENTED_BOUNDARY;
}

BOOLEAN
_Triangulation2::
collinearBetween(const Point& p, const Point& q, const Point& r) const
{
  // return true if point q is strictly between p and r
  // p,q and r are supposed to be collinear points
  _ComparisonResult cPr = compareX(p, r);
  _ComparisonResult cPq;
  _ComparisonResult cQr;
  if(cPr == EQUAL) {
    cPq = compareY(p, q);
    cQr = compareY(q, r);
  } else {
    cPq = compareX(p, q);
    cQr = compareX(q, r);
  }
  return ( (cPq == SMALLER) && (cQr == SMALLER) ) ||
         ( (cPq == LARGER) && (cQr == LARGER) );
}

_ComparisonResult
_Triangulation2::
compareX(const Point& p, const Point& q) const
{
  return ((_ComparisonResult)(_PlanarPredicates::compareX(p, q)));
}

_ComparisonResult
_Triangulation2::
compareXy(const Point& p, const Point& q) const
{
  return ((_ComparisonResult)(_PlanarPredicates::compareXY(p, q)));
}

_ComparisonResult
_Triangulation2::
compareY(const Point& p, const Point& q) const
{
  return ((_ComparisonResult)(_PlanarPredicates::compareY(p, q)));
}

BOOLEAN
_Triangulation2::
xyEqual(const Point& p, const Point& q) const
{
  return compareX(p,q)== EQUAL && compareY(p,q)== EQUAL ;
}

_Orientation
_Triangulation2::
orientation(const Point& p, const Point& q,const Point& r ) const
{
  return ((_Orientation)(_PlanarPredicates::orientation(p, q, r)));
}

_Triangulation2::Point
_Triangulation2::
circumcenter(FaceHandle f) const
{
  return _PlanarConstructions::circumcenter(f->vertex(0)->point(),
                                            f->vertex(1)->point(),
                                            f->vertex(2)->point());
}

/** Face of p, and place of p in it (see `_PointLocator`). The search begins at `start`. */
_Triangulation2::FaceHandle
_Triangulation2::
locate(const Point & p,
       LocateType & lt, int & li,
       FaceHandle start) const
{
  _PointLocator locator(*this);
  return locator.locate(p, lt, li, start);
}

_Triangulation2::FaceHandle
_Triangulation2::
locate(const Point & p, FaceHandle start) const
{
  LocateType lt;
  int li;
  return locate(p, lt, li, start);
}

_Triangulation2::VertexHandle
_Triangulation2::
starHole(const Point& p,
         const ArrayList<Edge>& boundary,
         const ArrayList<FaceHandle>& reusable)
{
  VertexHandle v = dataStructure.starHole(boundary, reusable);
  v->setPoint(p);
  return v;
}
