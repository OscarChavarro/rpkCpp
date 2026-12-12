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

#ifndef CGAL_TRIANGULATION_2_H
#define CGAL_TRIANGULATION_2_H

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/triangulationDataStructure/_FilterIterator.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/triangulationDataStructure/_TriangulationUtils2.h"

#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/triangulationDataStructure/_TriangulationDataStructure2.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/constrainedDelaunay/_TriangulationVertexBase2.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/constrainedDelaunay/_TriangulationFaceBase2.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/constrainedDelaunay/internal/_TriangulationLineFaceCirculator2.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/holeFilling/_DelaunayHoleFiller.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/pointLocation/_PointLocator.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/planar/_PlanarConstructions.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/planar/_PlanarPredicates.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/planar/_PlanarSegment.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/planar/_PlanarTriangle.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/constrainedDelaunay/_Sign.h"

/**
 * Triangulation of a set of points: basic triangulation of section [BOIS2002].2.1. The faces cover
 * the convex hull of the points.
 *
 * The outside is also covered by faces: each one joins an edge of the convex hull with the infinite
 * vertex, that does not have a position (section [BOIS2002].3). That way each edge has two faces,
 * and the combinatorial part is always a triangulated sphere. See figure [BOIS2002].1.
 *
 * From the three layers of section [BOIS2002].4.2, this class is the top one: it adds the geometry
 * to the combinatorial part, `Tds`, that does not know the positions of its vertices. The
 * geometric traits of CGAL, that are the other parameter of the original class, have been replaced
 * by `_PlanarPredicates` and `_PlanarConstructions`.
 *
 * The algorithms that only use a triangulation are in their own classes: `_PointLocator` for the
 * point location, and `_DelaunayHoleFiller` for the deletion of vertices. The test that the
 * Delaunay subclasses share, `sideOfOrientedCircle`, is in this one.
 */
template < class Tds = _TriangulationDataStructure2 <
                             _TriangulationVertexBase2<>,
                             _TriangulationFaceBase2<> > >
class _Triangulation2
  : public _TriangulationCwCcw2
{
  typedef _Triangulation2<Tds>             Self;

public:
  typedef Tds                                 TriangulationDataStructure;

  // point types
  typedef typename Tds::Vertex::Point         Point;

  typedef typename Tds::Edge                   Edge;
  typedef typename Tds::VertexHandle          VertexHandle;
  typedef typename Tds::FaceHandle            FaceHandle;

  typedef typename Tds::FaceCirculator        FaceCirculator;
  typedef typename Tds::EdgeCirculator        EdgeCirculator;

  typedef typename Tds::FaceIterator          AllFacesIterator;
  typedef typename Tds::EdgeIterator          AllEdgesIterator;
  typedef typename Tds::VertexIterator        AllVerticesIterator;

  // This class is used to generate the Finite_*_iterators.
  class InfiniteTester
  {
    const _Triangulation2 *triangulation;
  public:

    InfiniteTester(const _Triangulation2 *tr)
    : triangulation(tr)
    {}

    bool operator()(const AllVerticesIterator & vit) const  {
      return triangulation->isInfinite(vit);
    }
    bool operator()(const AllFacesIterator & fit ) const {
      return triangulation->isInfinite(fit);
    }
    bool operator()(const AllEdgesIterator & eit) const {
      return triangulation->isInfinite(eit);
    }
  };

  //We derive in order to add a conversion to handle.
  class FiniteVerticesIterator :
    public _FilterIterator<AllVerticesIterator, InfiniteTester>
  {
    typedef _FilterIterator<AllVerticesIterator, InfiniteTester> Base;
    typedef FiniteVerticesIterator                          Self;
  public:
    FiniteVerticesIterator(const Base &b) : Base(b) {}
    Self & operator++() { Base::operator++(); return *this; }
    Self operator++(int) { Self tmp(*this); ++(*this); return tmp; }
    operator const VertexHandle&() const { return Base::base(); }
  };

  class FiniteFacesIterator
    : public _FilterIterator<AllFacesIterator, InfiniteTester>
  {
    typedef _FilterIterator<AllFacesIterator, InfiniteTester> Base;
    typedef FiniteFacesIterator                           Self;
  public:
    FiniteFacesIterator(const Base &b) : Base(b) {}
    Self & operator++() { Base::operator++(); return *this; }
    Self operator++(int) { Self tmp(*this); ++(*this); return tmp; }
    operator const FaceHandle&() const { return Base::base(); }
  };

  typedef _FilterIterator<AllEdgesIterator,
                           InfiniteTester>    FiniteEdgesIterator;

  typedef _TriangulationLineFaceCirculator2<Self>  LineFaceCirculator;

  // Range types

  typedef typename Tds::FaceHandles           AllFaceHandles;

  typedef _IteratorRange<_HandleIterator<FiniteFacesIterator,
                                       FaceHandle> >         FiniteFaceHandles;
  typedef _IteratorRange<FiniteEdgesIterator>                    FiniteEdges;

  enum LocateType {VERTEX=0,
        EDGE, //1
        FACE, //2
        OUTSIDE_CONVEX_HULL, //3
        OUTSIDE_AFFINE_HULL}; //4

protected:
  Tds dataStructure;
  VertexHandle infiniteVertexHandle;

public:
  // CONSTRUCTORS
  _Triangulation2();

  // Destructor
  ~_Triangulation2() = default;

  //ACCESS FUNCTION
  const Tds & tds() const { return dataStructure;}
  Tds & tds() { return dataStructure;}
  int dimension() const { return dataStructure.dimension();}
  long numberOfVertices() const {return dataStructure.numberOfVertices() - 1;}
  VertexHandle infiniteVertex() const;
  VertexHandle finiteVertex() const;
  FaceHandle infiniteFace() const;
  InfiniteTester infiniteTester() const;

  // TEST INFINITE FEATURES AND OTHER FEATURES
  bool isInfinite(FaceHandle f) const;
  bool isInfinite(VertexHandle v) const;
  bool isInfinite(FaceHandle f, int i) const;
  bool isInfinite(const Edge& e) const;
  bool isInfinite(const AllEdgesIterator& ei) const;
  bool isEdge(VertexHandle va, VertexHandle vb, FaceHandle& fr,
              int & i) const;
  bool includesEdge(VertexHandle va, VertexHandle vb,
                    VertexHandle& vbb,
                    FaceHandle& fr, int & i) const;

  // GEOMETRIC FEATURES AND CONSTRUCTION
  const Point& point(FaceHandle f, int i) const;

  _PlanarSegment segment(const Edge& e) const;
  _PlanarTriangle triangle(FaceHandle f) const;
  Point circumcenter(FaceHandle f) const;

  _PlanarSegment geometry(const Edge& e) const { return segment(e); }
  _PlanarTriangle geometry(FaceHandle f) const { return triangle(f); }

  //MOVE - INSERTION - DELETION - Flip
public:

  VertexHandle insertFirst(const Point& p);
  VertexHandle insertSecond(const Point& p);
  VertexHandle insertInEdge(const Point& p, FaceHandle f,int i);
  VertexHandle insertInFace(const Point& p, FaceHandle f);
  VertexHandle insertOutsideConvexHull(const Point& p, FaceHandle f);
  VertexHandle insertOutsideAffineHull(const Point& p);
  VertexHandle insert(const Point& p,
                      LocateType lt,
                      FaceHandle loc, int li );

  void removeFirst(VertexHandle v);
  void removeSecond(VertexHandle v);

  // POINT LOCATION
  /** Face of p, and place of p in it (see `_PointLocator`). The search begins at `start`. */
  FaceHandle
  locate(const Point & p,
         LocateType & lt, int & li,
         FaceHandle start = FaceHandle()) const
  {
    return _PointLocator<Self>(*this).locate(p, lt, li, start);
  }

  FaceHandle
  locate(const Point & p, FaceHandle start = FaceHandle()) const
  {
    LocateType lt;
    int li;
    return locate(p, lt, li, start);
  }

  //TRAVERSING : ITERATORS AND CIRCULATORS
  FiniteFacesIterator finiteFacesBegin() const;
  FiniteFacesIterator finiteFacesEnd() const;
  FiniteFaceHandles finiteFaceHandles() const;

  FiniteVerticesIterator finiteVerticesBegin() const;
  FiniteVerticesIterator finiteVerticesEnd() const;

  FiniteEdgesIterator finiteEdgesBegin() const;
  FiniteEdgesIterator finiteEdgesEnd() const;
  FiniteEdges finiteEdges() const;

  AllFacesIterator allFacesBegin() const;
  AllFacesIterator allFacesEnd() const;
  AllFaceHandles allFaceHandles() const;

  AllVerticesIterator allVerticesBegin() const;
  AllVerticesIterator allVerticesEnd() const;

  AllEdgesIterator allEdgesBegin() const;
  AllEdgesIterator allEdgesEnd() const;

  FaceCirculator incidentFaces( VertexHandle v,
                                FaceHandle f = FaceHandle()) const;
  EdgeCirculator incidentEdges(VertexHandle v,
                               FaceHandle f = FaceHandle()) const;

  int mirrorIndex(FaceHandle v, int i) const;
  Edge mirrorEdge(Edge e) const;

  _OrientedSide
  sideOfOrientedCircle(const Point &p0, const Point &p1, const Point &p2,
                       const Point &p, bool perturb) const;

  _OrientedSide
  sideOfOrientedCircle(FaceHandle f, const Point & p, bool perturb = false) const;

  bool
  collinearBetween(const Point& p, const Point& q, const Point& r)
  const;

  _ComparisonResult compareX(const Point& p, const Point& q) const;
  _ComparisonResult compareXy(const Point& p, const Point& q) const;
  _ComparisonResult compareY(const Point& p, const Point& q) const;
  bool               xyEqual(const Point& p, const Point& q) const;

  _Orientation orientation(const Point& p,
                           const Point& q,
                           const Point& r) const;

protected:
  void remove1D(VertexHandle v);
  bool testDimDown(VertexHandle v) const;

public:
  FaceHandle createFace(FaceHandle f1d, int i1,
                        FaceHandle f2, int i2,
                        FaceHandle f3, int i3);
  FaceHandle createFace(FaceHandle f1, int i1,
                        FaceHandle f2, int i2);
  FaceHandle createFace(FaceHandle f, int i, VertexHandle v);
  FaceHandle createFace(VertexHandle v1, VertexHandle v2,VertexHandle v3);
  void deleteFace(FaceHandle f);
  void deleteVertex(VertexHandle v);

private:
  VertexHandle insertOutsideConvexHull1(const Point& p, FaceHandle f);
  VertexHandle insertOutsideConvexHull2(const Point& p, FaceHandle f);

public:

VertexHandle starHole(const Point& p,
                      const java::ArrayList<Edge>& boundary,
                      const java::ArrayList<FaceHandle>& reusable)
{
  VertexHandle v = dataStructure.starHole(boundary, reusable);
  v->setPoint(p);
  return v;
}
};

// CONSTRUCTORS
template < class Tds >
_Triangulation2<Tds>::
_Triangulation2()
  : dataStructure()
{
  infiniteVertexHandle = dataStructure.insertFirst();
}

template < class Tds >
inline
typename _Triangulation2<Tds>::VertexHandle
_Triangulation2<Tds>::
infiniteVertex() const
{
  return infiniteVertexHandle;
}

template < class Tds >
inline
typename _Triangulation2<Tds>::VertexHandle
_Triangulation2<Tds>::
finiteVertex() const
{
  return (finiteVerticesBegin());
}

template < class Tds >
inline
typename _Triangulation2<Tds>::FaceHandle
_Triangulation2<Tds>::
infiniteFace() const
{
  return infiniteVertex()->face();
}

template < class Tds >
inline
typename _Triangulation2<Tds>::InfiniteTester
_Triangulation2<Tds>::
infiniteTester() const
{
  return InfiniteTester(this);
}

template < class Tds >
inline bool
_Triangulation2<Tds>::
isInfinite(FaceHandle f) const
{
  return f->hasVertex(infiniteVertex());
}

template < class Tds >
inline bool
_Triangulation2<Tds>::
isInfinite(VertexHandle v) const
{
  return v == infiniteVertex();
}

template < class Tds >
inline bool
_Triangulation2<Tds>::
isInfinite(FaceHandle f, int i) const
{
  return isInfinite(f->vertex(ccw(i))) ||
         isInfinite(f->vertex(cw(i)));
}

template < class Tds >
inline bool
_Triangulation2<Tds>::
isInfinite(const Edge& e) const
{
  return isInfinite(e.first,e.second);
}

template < class Tds >
inline bool
_Triangulation2<Tds>::
isInfinite(const AllEdgesIterator& ei) const
{
  return isInfinite(*ei);
}

template < class Tds >
inline bool
_Triangulation2<Tds>::
isEdge(VertexHandle va, VertexHandle vb, FaceHandle& fr, int & i) const
{
  return dataStructure.isEdge(va, vb, fr, i);
}

template < class Tds >
bool
_Triangulation2<Tds>::
includesEdge(VertexHandle va, VertexHandle vb,
             VertexHandle & vbb,
             FaceHandle& fr, int & i) const
// returns true if the line segment ab contains an edge e of t
// incident to a, false otherwise
// if true, vbb becomes the vertex of e distinct from a
// fr is the face incident to e and e=(fr,i)
// fr is on the right side of a->b
{
  VertexHandle v;
  _Orientation orient;
  int indv;
  EdgeCirculator ec = incidentEdges(va), done(ec);
  if (ec != nullptr) {
    do {
      //find the index of the other vertex of *ec
      indv = 3 - ((*ec).first)->index(va) - (*ec).second ;
      v = ((*ec).first)->vertex(indv);
      if (!isInfinite(v)) {
        if (v==vb) {
          vbb = vb;
          fr=(*ec).first;
          i= (*ec).second;
          return true;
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
            return true;
          }
        }
      }
    } while (++ec != done);
  }
  return false;
}

template < class Tds >
const typename _Triangulation2<Tds>::Point&
_Triangulation2<Tds>::
point(FaceHandle f, int i) const
{
  return f->vertex(i)->point();
}

template < class Tds >
_PlanarSegment
_Triangulation2<Tds>::
segment(const Edge& e) const
{
  return _PlanarSegment(e.first->vertex(ccw(e.second))->point(),
                        e.first->vertex( cw(e.second))->point());
}

template < class Tds >
_PlanarTriangle
_Triangulation2<Tds>::
triangle(FaceHandle f) const
{
  return _PlanarTriangle(f->vertex(0)->point(),
                         f->vertex(1)->point(),
                         f->vertex(2)->point());
}

template < class Tds >
typename _Triangulation2<Tds>::VertexHandle
_Triangulation2<Tds>::
insertFirst(const Point& p)
{
  VertexHandle v = dataStructure.insertSecond();
  v->setPoint(p);
  return v;
}

template < class Tds >
typename _Triangulation2<Tds>::VertexHandle
_Triangulation2<Tds>::
insertSecond(const Point& p)
{
   VertexHandle v = dataStructure.insertDimUp(infiniteVertex(), true);
   v->setPoint(p);
   return v;
}

/** Second case of `insert`: the two faces of the edge are split in two. */
template < class Tds >
typename _Triangulation2<Tds>::VertexHandle
_Triangulation2<Tds>::
insertInEdge(const Point& p, FaceHandle f,int i)
{
  VertexHandle v = dataStructure.insertInEdge(f,i);
  v->setPoint(p);
  return v;
}

/** First case of `insert`: the face is split in three. */
template < class Tds >
typename _Triangulation2<Tds>::VertexHandle
_Triangulation2<Tds>::
insertInFace(const Point& p, FaceHandle f)
{
  VertexHandle v= dataStructure.insertInFace(f);
  v->setPoint(p);
  return v;
}

/** Third case of `insert`. The face is the infinite one that contains the point. */
template < class Tds >
typename _Triangulation2<Tds>::VertexHandle
_Triangulation2<Tds>::
insertOutsideConvexHull(const Point& p, FaceHandle f)
{
  VertexHandle v;
  if (dimension() == 1)
    v=insertOutsideConvexHull1(p, f);
  else
    v=insertOutsideConvexHull2(p, f);

  v->setPoint(p);
  return v;
}

template < class Tds >
typename _Triangulation2<Tds>::VertexHandle
_Triangulation2<Tds>::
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
template < class Tds >
typename _Triangulation2<Tds>::VertexHandle
_Triangulation2<Tds>::
insertOutsideConvexHull2(const Point& p, FaceHandle f)
{
  int li = f->index(infiniteVertex());

  java::ArrayList<FaceHandle> ccwlist;
  java::ArrayList<FaceHandle> cwlist;

  FaceCirculator fc = incidentFaces(infiniteVertex(), f);
  bool done = false;
  while(! done) {
    fc--;
    li = fc->index(infiniteVertex());
    const Point& q = fc->vertex(ccw(li))->point();
    const Point& r = fc->vertex(cw(li))->point();
    if(orientation(p,q,r) == LEFT_TURN ) { ccwlist.add(fc); }
    else {done=true;}
  }

  fc = incidentFaces(infiniteVertex(), f);
  done = false;
  while(! done){
    fc++;
    li = fc->index(infiniteVertex());
    const Point& q = fc->vertex(ccw(li))->point();
    const Point& r = fc->vertex(cw(li))->point();
    if(orientation(p,q,r) == LEFT_TURN ) { cwlist.add(fc);}
    else {done=true;}
  }

  VertexHandle v = dataStructure.insertInFace(f);
  v->setPoint(p);

  FaceHandle fh;
  for(long i = 0; i < ccwlist.size(); ++i) {
    fh = ccwlist.get(i);
    li = ccw(fh->index(infiniteVertex()));
    dataStructure.flip( fh, li);
  }

  for(long i = 0; i < cwlist.size(); ++i) {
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
template < class Tds >
typename _Triangulation2<Tds>::VertexHandle
_Triangulation2<Tds>::
insertOutsideAffineHull(const Point& p)
{
  bool conform = false;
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
template < class Tds >
typename _Triangulation2<Tds>::VertexHandle
_Triangulation2<Tds>::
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
  return VertexHandle();
}

template < class Tds >
inline void
_Triangulation2<Tds>::
removeFirst(VertexHandle v)
{
  dataStructure.removeSecond(v);
  return;
}

template < class Tds >
inline void
_Triangulation2<Tds>::
removeSecond(VertexHandle v)
{
  dataStructure.removeDimDown(v);
  return;
}

template < class Tds >
inline void
_Triangulation2<Tds>::
remove1D(VertexHandle v)
{
  dataStructure.remove1D(v);
}

template < class Tds >
bool
_Triangulation2<Tds>::
testDimDown(VertexHandle v) const
{
  //test the dimensionality of the resulting triangulation
  //upon removing of vertex v
  //it goes down to 1 iff
  // 1) any finite face is incident to v
  // 2) all vertices are collinear
  bool dim1 = true;
  FiniteFacesIterator fit = finiteFacesBegin();
  while (dim1==true && fit != finiteFacesEnd()) {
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

template < class Tds >
inline
typename _Triangulation2<Tds>::FaceHandle
_Triangulation2<Tds>::
createFace(FaceHandle f1, int i1,
           FaceHandle f2, int i2,
           FaceHandle f3, int i3)
{
  return dataStructure.createFace(f1, i1, f2, i2, f3, i3);
}

template < class Tds >
inline
typename _Triangulation2<Tds>::FaceHandle
_Triangulation2<Tds>::
createFace(FaceHandle f1, int i1,
           FaceHandle f2, int i2)
{
  return dataStructure.createFace(f1, i1, f2, i2);
}

template < class Tds >
inline
typename _Triangulation2<Tds>::FaceHandle
_Triangulation2<Tds>::
createFace(FaceHandle f, int i, VertexHandle v)
{
  return dataStructure.createFace(f, i, v);
}

template < class Tds >
inline
typename _Triangulation2<Tds>::FaceHandle
_Triangulation2<Tds>::
createFace(VertexHandle v1, VertexHandle v2, VertexHandle v3)
{
  return dataStructure.createFace(v1, v2, v3);
}

template < class Tds >
inline
void
_Triangulation2<Tds>::
deleteFace(FaceHandle f)
{
  dataStructure.deleteFace(f);
}

template < class Tds >
inline
void
_Triangulation2<Tds>::
deleteVertex(VertexHandle v)
{
  dataStructure.deleteVertex(v);
}

template < class Tds >
typename _Triangulation2<Tds>::FiniteFacesIterator
_Triangulation2<Tds>::
finiteFacesBegin() const
{
  if ( dimension() < 2 )
    return finiteFacesEnd();
  return _FilterIterator<AllFacesIterator, InfiniteTester>(allFacesEnd(), InfiniteTester(this), allFacesBegin());
}

template < class Tds >
typename _Triangulation2<Tds>::FiniteFacesIterator
_Triangulation2<Tds>::
finiteFacesEnd() const
{
  return _FilterIterator<AllFacesIterator, InfiniteTester>(allFacesEnd(), InfiniteTester(this));
}

template < class Tds >
typename _Triangulation2<Tds>::FiniteFaceHandles
_Triangulation2<Tds>::
finiteFaceHandles() const
{
  return handleRange<FaceHandle>(finiteFacesBegin(), finiteFacesEnd());
}

template < class Tds >
typename _Triangulation2<Tds>::FiniteVerticesIterator
_Triangulation2<Tds>::
finiteVerticesBegin() const
{
  if ( numberOfVertices() <= 0 )
    return finiteVerticesEnd();
  return _FilterIterator<AllVerticesIterator, InfiniteTester>(allVerticesEnd(), InfiniteTester(this), allVerticesBegin());
}

template < class Tds >
typename _Triangulation2<Tds>::FiniteVerticesIterator
_Triangulation2<Tds>::
finiteVerticesEnd() const
{
  return _FilterIterator<AllVerticesIterator, InfiniteTester>(allVerticesEnd(), InfiniteTester(this));
}

template < class Tds >
typename _Triangulation2<Tds>::FiniteEdgesIterator
_Triangulation2<Tds>::
finiteEdgesBegin() const
{
  if ( dimension() < 1 )
    return finiteEdgesEnd();
  return _FilterIterator<AllEdgesIterator, InfiniteTester>(allEdgesEnd(), infiniteTester(), allEdgesBegin());
}

template < class Tds >
typename _Triangulation2<Tds>::FiniteEdgesIterator
_Triangulation2<Tds>::
finiteEdgesEnd() const
{
  return _FilterIterator<AllEdgesIterator, InfiniteTester>(allEdgesEnd(), infiniteTester());
}

template < class Tds >
typename _Triangulation2<Tds>::FiniteEdges
_Triangulation2<Tds>::
finiteEdges() const
{
  return FiniteEdges(finiteEdgesBegin(), finiteEdgesEnd());
}

template < class Tds >
typename _Triangulation2<Tds>::AllFacesIterator
_Triangulation2<Tds>::
allFacesBegin() const
{
  return dataStructure.facesBegin();
}
template < class Tds >
typename _Triangulation2<Tds>::AllFacesIterator
_Triangulation2<Tds>::
allFacesEnd() const
{
  return dataStructure.facesEnd();
}

template < class Tds >
typename _Triangulation2<Tds>::AllFaceHandles
_Triangulation2<Tds>::
allFaceHandles() const
{
  return dataStructure.faceHandles();
}

template < class Tds >
typename _Triangulation2<Tds>::AllVerticesIterator
_Triangulation2<Tds>::
allVerticesBegin() const
{
  return dataStructure.verticesBegin();
}

template < class Tds >
typename _Triangulation2<Tds>::AllVerticesIterator
_Triangulation2<Tds>::
allVerticesEnd() const
{
  return dataStructure.verticesEnd();
}

template < class Tds >
typename _Triangulation2<Tds>::AllEdgesIterator
_Triangulation2<Tds>::
allEdgesBegin() const
{
  return dataStructure.edgesBegin();
}

template < class Tds >
typename _Triangulation2<Tds>::AllEdgesIterator
_Triangulation2<Tds>::
allEdgesEnd() const
{
  return dataStructure.edgesEnd();
}

template < class Tds >
inline
typename _Triangulation2<Tds>::FaceCirculator
_Triangulation2<Tds>::
incidentFaces(VertexHandle v, FaceHandle f) const
{
  return dataStructure.incidentFaces(v,f);
}

template < class Tds >
inline
typename _Triangulation2<Tds>::EdgeCirculator
_Triangulation2<Tds>::
incidentEdges(VertexHandle v, FaceHandle f) const
{
  return dataStructure.incidentEdges(v,f);
}

template < class Tds >
inline
int
_Triangulation2<Tds>::
mirrorIndex(FaceHandle f, int i) const
{
  return dataStructure.mirrorIndex(f,i);
}

template < class Tds >
inline
typename _Triangulation2<Tds>::Edge
_Triangulation2<Tds>::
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
template < class Tds >
_OrientedSide
_Triangulation2<Tds>::
sideOfOrientedCircle(const Point &p0, const Point &p1, const Point &p2,
                     const Point &p, bool perturb) const
{
  // no reason for such precondition and it invalidates fast removal in Delaunay

  _OrientedSide os = static_cast<_OrientedSide>(_PlanarPredicates::sideOfOrientedCircle(p0, p1, p2, p));

  if ((os != ON_ORIENTED_BOUNDARY) || (! perturb))
    return os;

  // We are now in a degenerate case => we do a symbolic perturbation.

  // We sort the points lexicographically.
  const Point * points[4] = {&p0, &p1, &p2, &p};
  for (int i = 1; i < 4; ++i) {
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
  for (int i=3; i>0; --i) {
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
template < class Tds >
_OrientedSide
_Triangulation2<Tds>::
sideOfOrientedCircle(FaceHandle f, const Point & p, bool perturb) const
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

template < class Tds >
bool
_Triangulation2<Tds>::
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

template < class Tds >
inline
_ComparisonResult
_Triangulation2<Tds>::
compareX(const Point& p, const Point& q) const
{
  return static_cast<_ComparisonResult>(_PlanarPredicates::compareX(p, q));
}

template < class Tds >
inline
_ComparisonResult
_Triangulation2<Tds>::
compareXy(const Point& p, const Point& q) const
{
  return static_cast<_ComparisonResult>(_PlanarPredicates::compareXY(p, q));
}

template < class Tds >
inline
_ComparisonResult
_Triangulation2<Tds>::
compareY(const Point& p, const Point& q) const
{
  return static_cast<_ComparisonResult>(_PlanarPredicates::compareY(p, q));
}

template < class Tds >
inline
bool
_Triangulation2<Tds>::
xyEqual(const Point& p, const Point& q) const
{
  return compareX(p,q)== EQUAL && compareY(p,q)== EQUAL ;
}

template < class Tds >
inline
_Orientation
_Triangulation2<Tds>::
orientation(const Point& p, const Point& q,const Point& r ) const
{
  return static_cast<_Orientation>(_PlanarPredicates::orientation(p, q, r));
}

template < class Tds >
typename _Triangulation2<Tds>::Point
_Triangulation2<Tds>::
circumcenter(FaceHandle f) const
{
  return _PlanarConstructions::circumcenter(f->vertex(0)->point(),
                                            f->vertex(1)->point(),
                                            f->vertex(2)->point());
}

#endif //CGAL_TRIANGULATION_2_H
