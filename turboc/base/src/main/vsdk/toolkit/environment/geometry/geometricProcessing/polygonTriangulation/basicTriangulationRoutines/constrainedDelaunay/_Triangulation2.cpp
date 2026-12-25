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
  infiniteVertexHandleRef = dataStructure.insertFirst();
}

_Triangulation2::VertexHandle
_Triangulation2::
infiniteVertex() const
{
  return infiniteVertexHandleRef;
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
isInfinite(FaceHandle fRef) const
{
  return fRef->hasVertex(infiniteVertex());
}

BOOLEAN
_Triangulation2::
isInfinite(VertexHandle vRef) const
{
  return vRef == infiniteVertex();
}

BOOLEAN
_Triangulation2::
isInfinite(FaceHandle fRef, int i) const
{
  return isInfinite(fRef->vertex(ccw(i))) ||
         isInfinite(fRef->vertex(cw(i)));
}

BOOLEAN
_Triangulation2::
isInfinite(const Edge& e) const
{
  return isInfinite(e.getFirst(),e.getSecond());
}

BOOLEAN
_Triangulation2::
isInfinite(const AllEdgesIterator& ei) const
{
  return isInfinite(*ei);
}

BOOLEAN
_Triangulation2::
isEdge(VertexHandle vaRef, VertexHandle vbRef, FaceHandle& frRef, int & i) const
{
  return dataStructure.isEdge(vaRef, vbRef, frRef, i);
}

BOOLEAN
_Triangulation2::
includesEdge(VertexHandle vaRef, VertexHandle vbRef,
             VertexHandle & vbbRef,
             FaceHandle& frRef, int & i) const
// returns true if the line segment ab contains an edge e of t
// incident to a, false otherwise
// if true, vbb becomes the vertex of e distinct from a
// fr is the face incident to e and e=(fr,i)
// fr is on the right side of a->b
{
  /// ARENA: vertex of the `_CompactContainer` of the triangulation; valid until it is erased.
  VertexHandle vRef = NULL;
  _Orientation orient;
  int indv;
  EdgeCirculator ec = incidentEdges(vaRef), done(ec);
  if (!ec.isEmpty()) {
    do {
      //find the index of the other vertex of *ec
      indv = 3 - ((*ec).getFirst())->index(vaRef) - (*ec).getSecond() ;
      vRef = ((*ec).getFirst())->vertex(indv);
      if (!isInfinite(vRef)) {
        if (vRef==vbRef) {
          vbbRef = vbRef;
          frRef=(*ec).getFirst();
          i= (*ec).getSecond();
          return TRUE;
        }
        else {
          orient = orientation(vaRef->point(),
                               vbRef->point(),
                               vRef->point());
          if((orient==COLLINEAR) &&
             (collinearBetween (vaRef->point(),
                                 vRef->point(),
                                 vbRef->point()))) {
            vbbRef = vRef;
            frRef=(*ec).getFirst();
            i= (*ec).getSecond();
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
point(FaceHandle fRef, int i) const
{
  return fRef->vertex(i)->point();
}

_PlanarSegment
_Triangulation2::
segment(const Edge& e) const
{
  return _PlanarSegment(e.getFirst()->vertex(ccw(e.getSecond()))->point(),
                        e.getFirst()->vertex( cw(e.getSecond()))->point());
}

_PlanarTriangle
_Triangulation2::
triangle(FaceHandle fRef) const
{
  return _PlanarTriangle(fRef->vertex(0)->point(),
                         fRef->vertex(1)->point(),
                         fRef->vertex(2)->point());
}

_Triangulation2::VertexHandle
_Triangulation2::
insertFirst(const Point& p)
{
  /// ARENA: vertex of the `_CompactContainer` of the triangulation; valid until it is erased.
  VertexHandle vRef = dataStructure.insertSecond();
  vRef->setPoint(p);
  return vRef;
}

_Triangulation2::VertexHandle
_Triangulation2::
insertSecond(const Point& p)
{
   /// ARENA: vertex of the `_CompactContainer` of the triangulation; valid until it is erased.
   VertexHandle vRef = dataStructure.insertDimUp(infiniteVertex(), TRUE);
   vRef->setPoint(p);
   return vRef;
}

/** Second case of `insert`: the two faces of the edge are split in two. */
_Triangulation2::VertexHandle
_Triangulation2::
insertInEdge(const Point& p, FaceHandle fRef,int i)
{
  /// ARENA: vertex of the `_CompactContainer` of the triangulation; valid until it is erased.
  VertexHandle vRef = dataStructure.insertInEdge(fRef,i);
  vRef->setPoint(p);
  return vRef;
}

/** First case of `insert`: the face is split in three. */
_Triangulation2::VertexHandle
_Triangulation2::
insertInFace(const Point& p, FaceHandle fRef)
{
  /// ARENA: vertex of the `_CompactContainer` of the triangulation; valid until it is erased.
  VertexHandle vRef= dataStructure.insertInFace(fRef);
  vRef->setPoint(p);
  return vRef;
}

/** Third case of `insert`. The face is the infinite one that contains the point. */
_Triangulation2::VertexHandle
_Triangulation2::
insertOutsideConvexHull(const Point& p, FaceHandle fRef)
{
  /// ARENA: vertex of the `_CompactContainer` of the triangulation; valid until it is erased.
  VertexHandle vRef = NULL;
  if (dimension() == 1)
    vRef=insertOutsideConvexHull1(p, fRef);
  else
    vRef=insertOutsideConvexHull2(p, fRef);

  vRef->setPoint(p);
  return vRef;
}

_Triangulation2::VertexHandle
_Triangulation2::
insertOutsideConvexHull1(const Point& p, FaceHandle fRef)
{
  /// ARENA: vertex of the `_CompactContainer` of the triangulation; valid until it is erased.
  VertexHandle vRef=dataStructure.insertInEdge(fRef, 2);
  vRef->setPoint(p);
  return vRef;
}

/**
 * Links a point to the edges of the convex hull that it sees, as described in section
 * [BOIS2002].2.1 for the points outside of the hull. `ccwlist` and `cwlist` are the infinite faces
 * of those edges, at each side of `fRef`. The point is inserted in `fRef`, and then each one of the
 * others is joined to it with a flip.
 */
_Triangulation2::VertexHandle
_Triangulation2::
insertOutsideConvexHull2(const Point& p, FaceHandle fRef)
{
  int li = fRef->index(infiniteVertex());

  ArrayList<FaceHandle> ccwlist;
  ArrayList<FaceHandle> cwlist;

  FaceCirculator fc = incidentFaces(infiniteVertex(), fRef);
  BOOLEAN done = FALSE;
  while(! done) {
    fc--;
    li = fc->index(infiniteVertex());
    const Point& q = fc->vertex(ccw(li))->point();
    const Point& r = fc->vertex(cw(li))->point();
    if(orientation(p,q,r) == LEFT_TURN ) { ccwlist.add(fc); }
    else {done=TRUE;}
  }

  fc = incidentFaces(infiniteVertex(), fRef);
  done = FALSE;
  while(! done){
    fc++;
    li = fc->index(infiniteVertex());
    const Point& q = fc->vertex(ccw(li))->point();
    const Point& r = fc->vertex(cw(li))->point();
    if(orientation(p,q,r) == LEFT_TURN ) { cwlist.add(fc);}
    else {done=TRUE;}
  }

  /// ARENA: vertex of the `_CompactContainer` of the triangulation; valid until it is erased.
  VertexHandle vRef = dataStructure.insertInFace(fRef);
  vRef->setPoint(p);

  /// ARENA: face of the `_CompactContainer` of the triangulation; valid until it is erased.
  FaceHandle fhRef = NULL;
  long i;
  for(i = 0; i < ccwlist.size(); ++i) {
    fhRef = ccwlist.get(i);
    li = ccw(fhRef->index(infiniteVertex()));
    dataStructure.flip( fhRef, li);
  }

  for(i = 0; i < cwlist.size(); ++i) {
    fhRef = cwlist.get(i);
    li = cw(fhRef->index(infiniteVertex()));
    dataStructure.flip( fhRef, li);
  }

  //reset infiniteVertex()->face();
  fc = incidentFaces(vRef);
  while( ! isInfinite(fc)) { fc++;}
  infiniteVertex()->setFace(fc);

  return vRef;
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
    /// ARENA: face of the `_CompactContainer` of the triangulation; valid until it is erased.
    FaceHandle fRef = (*finiteEdgesBegin()).getFirst();
    _Orientation orient = orientation( fRef->vertex(0)->point(),
                                      fRef->vertex(1)->point(),
                                      p);
    conform = ( orient == COUNTERCLOCKWISE);
  }
  /// ARENA: vertex of the `_CompactContainer` of the triangulation; valid until it is erased.
  VertexHandle vRef = dataStructure.insertDimUp( infiniteVertex(), conform);
  vRef->setPoint(p);
  return vRef;
}

/**
 * Insertion of a point, with the cases of section [BOIS2002].2.1: it is in a face, that is split in
 * three; it is on an edge, whose two faces are split in two; or it is outside of the convex hull,
 * and then it is linked to the edges that it sees. The result is any triangulation: the subclasses
 * restore their properties after it.
 */
_Triangulation2::VertexHandle
_Triangulation2::
insert(const Point& p, LocateType lt, FaceHandle locRef, int li)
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
    return insertInFace(p,locRef);
  case EDGE:
    return insertInEdge(p,locRef,li);
  case OUTSIDE_CONVEX_HULL:
    return insertOutsideConvexHull(p,locRef);
  case OUTSIDE_AFFINE_HULL:
   return insertOutsideAffineHull(p);
  case VERTEX:
    return locRef->vertex(li);
  }
   // locate step failed
  return (VertexHandle)NULL;
}

void
_Triangulation2::
removeFirst(VertexHandle vRef)
{
  dataStructure.removeSecond(vRef);
  return;
}

void
_Triangulation2::
removeSecond(VertexHandle vRef)
{
  dataStructure.removeDimDown(vRef);
  return;
}

void
_Triangulation2::
remove1D(VertexHandle vRef)
{
  dataStructure.remove1D(vRef);
}

BOOLEAN
_Triangulation2::
testDimDown(VertexHandle vRef) const
{
  //test the dimensionality of the resulting triangulation
  //upon removing of vertex v
  //it goes down to 1 iff
  // 1) any finite face is incident to v
  // 2) all vertices are collinear
  BOOLEAN dim1 = TRUE;
  FiniteFacesIterator fit = finiteFacesBegin();
  while (dim1==TRUE && fit != finiteFacesEnd()) {
    dim1 = dim1 && fit->hasVertex(vRef);
    fit++;
  }
  FaceCirculator fic = incidentFaces(vRef);
  while (isInfinite(fic)) {++fic;}
  FaceCirculator done(fic);
  /// ARENA: face of the `_CompactContainer` of the triangulation; valid until it is erased.
  FaceHandle startRef(fic); int iv = startRef->index(vRef);
  const Point& p = startRef->vertex(cw(iv))->point();
  const Point& q = startRef->vertex(ccw(iv))->point();
  while ( dim1 && ++fic != done) {
    iv = fic->index(vRef);
    if (fic->vertex(ccw(iv)) != infiniteVertex()) {
      dim1 = dim1 &&
             orientation(p, q, fic->vertex(ccw(iv))->point()) == COLLINEAR;
    }
  }
  return dim1;
}

_Triangulation2::FaceHandle
_Triangulation2::
createFace(FaceHandle f1Ref, int i1,
           FaceHandle f2Ref, int i2,
           FaceHandle f3Ref, int i3)
{
  return dataStructure.createFace(f1Ref, i1, f2Ref, i2, f3Ref, i3);
}

_Triangulation2::FaceHandle
_Triangulation2::
createFace(FaceHandle f1Ref, int i1,
           FaceHandle f2Ref, int i2)
{
  return dataStructure.createFace(f1Ref, i1, f2Ref, i2);
}

_Triangulation2::FaceHandle
_Triangulation2::
createFace(FaceHandle fRef, int i, VertexHandle vRef)
{
  return dataStructure.createFace(fRef, i, vRef);
}

_Triangulation2::FaceHandle
_Triangulation2::
createFace(VertexHandle v1Ref, VertexHandle v2Ref, VertexHandle v3Ref)
{
  return dataStructure.createFace(v1Ref, v2Ref, v3Ref);
}

void
_Triangulation2::
deleteFace(FaceHandle fRef)
{
  dataStructure.deleteFace(fRef);
}

void
_Triangulation2::
deleteVertex(VertexHandle vRef)
{
  dataStructure.deleteVertex(vRef);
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
incidentFaces(VertexHandle vRef, FaceHandle fRef) const
{
  return dataStructure.incidentFaces(vRef,fRef);
}

_Triangulation2::EdgeCirculator
_Triangulation2::
incidentEdges(VertexHandle vRef, FaceHandle fRef) const
{
  return dataStructure.incidentEdges(vRef,fRef);
}

int
_Triangulation2::
mirrorIndex(FaceHandle fRef, int i) const
{
  return dataStructure.mirrorIndex(fRef,i);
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
  /// BORROW: the four points of the parameters; valid during the call.
  const Point * pointsRef[4] = {&p0, &p1, &p2, &p};
  int i;
  for (i = 1; i < 4; ++i) {
    for (int j = i; j > 0 && compareXy(*pointsRef[j], *pointsRef[j-1]) == SMALLER; --j) {
      /// BORROW: element of `pointsRef`; valid in this function; never deleted here.
      const Point * previousRef = pointsRef[j-1];
      pointsRef[j-1] = pointsRef[j];
      pointsRef[j] = previousRef;
    }
  }

  // We successively look whether the leading monomial, then 2nd monomial
  // of the determinant has non null coefficient.
  // 2 iterations are enough if p0p1p2 is positive: at most one of the
  // coefficients is null (section [DEVI2011].3.2)
  for (i=3; i>0; --i) {
    if (pointsRef[i] == &p)
      return ON_NEGATIVE_SIDE; // since p0 p1 p2 are non collinear
    // and "conceptually" positively oriented
    _Orientation o;
    if (pointsRef[i] == &p2 && (o = orientation(p0,p1,p)) != COLLINEAR )
      return _OrientedSide(o);
    if (pointsRef[i] == &p1 && (o = orientation(p0,p,p2)) != COLLINEAR )
      return _OrientedSide(o);
    if (pointsRef[i] == &p0 && (o = orientation(p,p1,p2)) != COLLINEAR )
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
sideOfOrientedCircle(FaceHandle fRef, const Point & p, BOOLEAN perturb) const
{
  if ( ! isInfinite(fRef) ) {
    return this->sideOfOrientedCircle(fRef->vertex(0)->point(),
                                         fRef->vertex(1)->point(),
                                         fRef->vertex(2)->point(),p, perturb);
  }

  int i = fRef->index(infiniteVertex());
  _Orientation o = orientation(fRef->vertex(ccw(i))->point(),
                              fRef->vertex(cw(i))->point(),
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
circumcenter(FaceHandle fRef) const
{
  return _PlanarConstructions::circumcenter(fRef->vertex(0)->point(),
                                            fRef->vertex(1)->point(),
                                            fRef->vertex(2)->point());
}

/** Face of p, and place of p in it (see `_PointLocator`). The search begins at `startRef`. */
_Triangulation2::FaceHandle
_Triangulation2::
locate(const Point & p,
       LocateType & lt, int & li,
       FaceHandle startRef) const
{
  _PointLocator locator(*this);
  return locator.locate(p, lt, li, startRef);
}

_Triangulation2::FaceHandle
_Triangulation2::
locate(const Point & p, FaceHandle startRef) const
{
  LocateType lt;
  int li;
  return locate(p, lt, li, startRef);
}

_Triangulation2::VertexHandle
_Triangulation2::
starHole(const Point& p,
         const ArrayList<Edge>& boundary,
         const ArrayList<FaceHandle>& reusable)
{
  /// ARENA: vertex of the `_CompactContainer` of the triangulation; valid until it is erased.
  VertexHandle vRef = dataStructure.starHole(boundary, reusable);
  vRef->setPoint(p);
  return vRef;
}
