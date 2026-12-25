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

#include <stddef.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/linealAlgebra/Vector2Dd.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/triangulationDataStructure/_FilterIterator.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/triangulationDataStructure/_TriangulationUtils2.h"

#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/triangulationDataStructure/_TriangulationDataStructure2.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/constrainedDelaunay/internal/_TriangulationLineFaceCirculator2.h"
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
class _Triangulation2
  : public _TriangulationCwCcw2
{
public:
  typedef _TriangulationDataStructure2        Tds;
  typedef _TriangulationDataStructure2        TriangulationDataStructure;

  // point types
  typedef Vector2Dd                           Point;

  typedef _HandlePair<_DelaunayMeshFaceBase2*, int> Edge;
  typedef _DelaunayMeshVertexBase2*           VertexHandle;
  typedef _DelaunayMeshFaceBase2*             FaceHandle;

  typedef _TriangulationDsFaceCirculator2     FaceCirculator;
  typedef _TriangulationDsEdgeCirculator2     EdgeCirculator;

  typedef _CompactContainerIterator<_DelaunayMeshFaceBase2>    AllFacesIterator;
  typedef _TriangulationDsEdgeIterator2       AllEdgesIterator;
  typedef _CompactContainerIterator<_DelaunayMeshVertexBase2>  AllVerticesIterator;

  // This class is used to generate the Finite_*_iterators.
  class InfiniteTester
  {
    /// BORROW: triangulation of the caller; must outlive this object; never deleted here.
    const _Triangulation2 *triangulationRef;
  public:

    /// BORROW: `trRef`: kept in attribute `triangulationRef` (see its owner); never deleted here.
    InfiniteTester(const _Triangulation2 *trRef)
    : triangulationRef(trRef)
    {}

    BOOLEAN operator()(const AllVerticesIterator & vit) const  {
      return triangulationRef->isInfinite((VertexHandle)vit);
    }
    BOOLEAN operator()(const AllFacesIterator & fit ) const {
      return triangulationRef->isInfinite((FaceHandle)fit);
    }
    BOOLEAN operator()(const AllEdgesIterator & eit) const {
      return triangulationRef->isInfinite(eit);
    }
  };

  //We derive in order to add a conversion to handle.
  class FiniteVerticesIterator :
    public _FilterIterator<_CompactContainerIterator<_DelaunayMeshVertexBase2>,
                           _Triangulation2::InfiniteTester,
                           _DelaunayMeshVertexBase2>
  {
    typedef _FilterIterator<_CompactContainerIterator<_DelaunayMeshVertexBase2>,
                            _Triangulation2::InfiniteTester,
                            _DelaunayMeshVertexBase2> Base;
  public:
    FiniteVerticesIterator(const Base &b) : Base(b) {}
    FiniteVerticesIterator & operator++() { Base::operator++(); return *this; }
    FiniteVerticesIterator operator++(int) { FiniteVerticesIterator tmp(*this); ++(*this); return tmp; }
    /// ARENA (return): vertex of the `_CompactContainer` of the triangulation; valid until it is
    /// erased.
    operator VertexHandle() const { return (VertexHandle)Base::base(); }
  };

  class FiniteFacesIterator :
    public _FilterIterator<_CompactContainerIterator<_DelaunayMeshFaceBase2>,
                           _Triangulation2::InfiniteTester,
                           _DelaunayMeshFaceBase2>
  {
    typedef _FilterIterator<_CompactContainerIterator<_DelaunayMeshFaceBase2>,
                            _Triangulation2::InfiniteTester,
                            _DelaunayMeshFaceBase2> Base;
  public:
    FiniteFacesIterator(const Base &b) : Base(b) {}
    FiniteFacesIterator & operator++() { Base::operator++(); return *this; }
    FiniteFacesIterator operator++(int) { FiniteFacesIterator tmp(*this); ++(*this); return tmp; }
    /// ARENA (return): face of the `_CompactContainer` of the triangulation; valid until it is
    /// erased.
    operator FaceHandle() const { return (FaceHandle)Base::base(); }
  };

  typedef _FilterIterator<_TriangulationDsEdgeIterator2,
                          _Triangulation2::InfiniteTester,
                          _HandlePair<_DelaunayMeshFaceBase2*, int> >  FiniteEdgesIterator;

  typedef _TriangulationLineFaceCirculator2  LineFaceCirculator;

  // Range types

  typedef _HandleIterator<
    _CompactContainerIterator<_DelaunayMeshFaceBase2>,
    _DelaunayMeshFaceBase2*>                              AllFaceHandleIterator;
  typedef _IteratorRange<_HandleIterator<
    _CompactContainerIterator<_DelaunayMeshFaceBase2>,
    _DelaunayMeshFaceBase2*> >                            AllFaceHandles;

  typedef _HandleIterator<_Triangulation2::FiniteFacesIterator,
                          _DelaunayMeshFaceBase2*>        FiniteFaceHandleIterator;
  typedef _IteratorRange<_HandleIterator<
    _Triangulation2::FiniteFacesIterator,
    _DelaunayMeshFaceBase2*> >                            FiniteFaceHandles;
  typedef _IteratorRange<_FilterIterator<
    _TriangulationDsEdgeIterator2,
    _Triangulation2::InfiniteTester,
    _HandlePair<_DelaunayMeshFaceBase2*, int> > >         FiniteEdges;

  enum LocateType {VERTEX=0,
        EDGE, //1
        FACE, //2
        OUTSIDE_CONVEX_HULL, //3
        OUTSIDE_AFFINE_HULL}; //4

protected:
  Tds dataStructure;
  /// ARENA: vertex of the `_CompactContainer` of the triangulation; valid until it is erased.
  VertexHandle infiniteVertexHandleRef;

public:
  // CONSTRUCTORS
  _Triangulation2();

  //ACCESS FUNCTION
  const Tds & tds() const { return dataStructure;}
  Tds & tds() { return dataStructure;}
  int dimension() const { return dataStructure.dimension();}
  long numberOfVertices() const {return dataStructure.numberOfVertices() - 1;}
  /// ARENA (return): vertex of the `_CompactContainer` of the triangulation; valid until it is
  /// erased.
  VertexHandle infiniteVertex() const;
  /// ARENA (return): vertex of the `_CompactContainer` of the triangulation; valid until it is
  /// erased.
  VertexHandle finiteVertex() const;
  /// ARENA (return): face of the `_CompactContainer` of the triangulation; valid until it is
  /// erased.
  FaceHandle infiniteFace() const;
  InfiniteTester infiniteTester() const;

  // TEST INFINITE FEATURES AND OTHER FEATURES
  /// ARENA: `fRef`: face of the `_CompactContainer` of the triangulation; valid until it is erased.
  BOOLEAN isInfinite(FaceHandle fRef) const;
  /// ARENA: `vRef`: vertex of the `_CompactContainer` of the triangulation; valid until it is
  /// erased.
  BOOLEAN isInfinite(VertexHandle vRef) const;
  /// ARENA: `fRef`: face of the `_CompactContainer` of the triangulation; valid until it is erased.
  BOOLEAN isInfinite(FaceHandle fRef, int i) const;
  BOOLEAN isInfinite(const Edge& e) const;
  BOOLEAN isInfinite(const AllEdgesIterator& ei) const;
  /// ARENA: `vaRef`, `vbRef`: vertex of the `_CompactContainer` of the triangulation; valid until
  /// it is erased.
  /// ARENA: `frRef`: face of the `_CompactContainer` of the triangulation; valid until it is
  /// erased.
  BOOLEAN isEdge(VertexHandle vaRef, VertexHandle vbRef, FaceHandle& frRef,
              int & i) const;
  /// ARENA: `vaRef`, `vbRef`, `vbbRef`: vertex of the `_CompactContainer` of the triangulation;
  /// valid until it is erased.
  /// ARENA: `frRef`: face of the `_CompactContainer` of the triangulation; valid until it is
  /// erased.
  BOOLEAN includesEdge(VertexHandle vaRef, VertexHandle vbRef,
                    VertexHandle& vbbRef,
                    FaceHandle& frRef, int & i) const;

  // GEOMETRIC FEATURES AND CONSTRUCTION
  /// ARENA: `fRef`: face of the `_CompactContainer` of the triangulation; valid until it is erased.
  const Point& point(FaceHandle fRef, int i) const;

  _PlanarSegment segment(const Edge& e) const;
  /// ARENA: `fRef`: face of the `_CompactContainer` of the triangulation; valid until it is erased.
  _PlanarTriangle triangle(FaceHandle fRef) const;
  /// ARENA: `fRef`: face of the `_CompactContainer` of the triangulation; valid until it is erased.
  Point circumcenter(FaceHandle fRef) const;

  _PlanarSegment geometry(const Edge& e) const { return segment(e); }
  /// ARENA: `fRef`: face of the `_CompactContainer` of the triangulation; valid until it is erased.
  _PlanarTriangle geometry(FaceHandle fRef) const { return triangle(fRef); }

  //MOVE - INSERTION - DELETION - Flip
public:

  /// ARENA (return): vertex of the `_CompactContainer` of the triangulation; valid until it is
  /// erased.
  VertexHandle insertFirst(const Point& p);
  /// ARENA (return): vertex of the `_CompactContainer` of the triangulation; valid until it is
  /// erased.
  VertexHandle insertSecond(const Point& p);
  /// ARENA: `fRef`: face of the `_CompactContainer` of the triangulation; valid until it is erased.
  /// ARENA (return): vertex of the `_CompactContainer` of the triangulation; valid until it is
  /// erased.
  VertexHandle insertInEdge(const Point& p, FaceHandle fRef,int i);
  /// ARENA: `fRef`: face of the `_CompactContainer` of the triangulation; valid until it is erased.
  /// ARENA (return): vertex of the `_CompactContainer` of the triangulation; valid until it is
  /// erased.
  VertexHandle insertInFace(const Point& p, FaceHandle fRef);
  /// ARENA: `fRef`: face of the `_CompactContainer` of the triangulation; valid until it is erased.
  /// ARENA (return): vertex of the `_CompactContainer` of the triangulation; valid until it is
  /// erased.
  VertexHandle insertOutsideConvexHull(const Point& p, FaceHandle fRef);
  /// ARENA (return): vertex of the `_CompactContainer` of the triangulation; valid until it is
  /// erased.
  VertexHandle insertOutsideAffineHull(const Point& p);
  /// ARENA: `locRef`: face of the `_CompactContainer` of the triangulation; valid until it is
  /// erased.
  /// ARENA (return): vertex of the `_CompactContainer` of the triangulation; valid until it is
  /// erased.
  VertexHandle insert(const Point& p,
                      LocateType lt,
                      FaceHandle locRef, int li );

  /// ARENA: `vRef`: vertex of the `_CompactContainer` of the triangulation; valid until it is
  /// erased.
  void removeFirst(VertexHandle vRef);
  /// ARENA: `vRef`: vertex of the `_CompactContainer` of the triangulation; valid until it is
  /// erased.
  void removeSecond(VertexHandle vRef);

  // POINT LOCATION
  /** Face of p, and place of p in it (see `_PointLocator`). The search begins at `startRef`. */
  /// ARENA: `startRef`: face of the `_CompactContainer` of the triangulation; valid until it is
  /// erased.
  /// BORROW (return): result of `_PointLocator::locate`; never deleted by the caller.
  FaceHandle
  locate(const Point & p,
         LocateType & lt, int & li,
         FaceHandle startRef = NULL) const;

  /// ARENA: `startRef`: face of the `_CompactContainer` of the triangulation; valid until it is
  /// erased.
  /// BORROW (return): result of `_Triangulation2::locate`; never deleted by the caller.
  FaceHandle
  locate(const Point & p, FaceHandle startRef = NULL) const;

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

  /// ARENA: `vRef`: vertex of the `_CompactContainer` of the triangulation; valid until it is
  /// erased.
  /// ARENA: `fRef`: face of the `_CompactContainer` of the triangulation; valid until it is erased.
  FaceCirculator incidentFaces( VertexHandle vRef,
                                FaceHandle fRef = NULL) const;
  /// ARENA: `vRef`: vertex of the `_CompactContainer` of the triangulation; valid until it is
  /// erased.
  /// ARENA: `fRef`: face of the `_CompactContainer` of the triangulation; valid until it is erased.
  EdgeCirculator incidentEdges(VertexHandle vRef,
                               FaceHandle fRef = NULL) const;

  /// ARENA: `vRef`: face of the `_CompactContainer` of the triangulation; valid until it is erased.
  int mirrorIndex(FaceHandle vRef, int i) const;
  Edge mirrorEdge(Edge e) const;

  _OrientedSide
  sideOfOrientedCircle(const Point &p0, const Point &p1, const Point &p2,
                       const Point &p, BOOLEAN perturb) const;

  /// ARENA: `fRef`: face of the `_CompactContainer` of the triangulation; valid until it is erased.
  _OrientedSide
  sideOfOrientedCircle(FaceHandle fRef, const Point & p, BOOLEAN perturb = FALSE) const;

  BOOLEAN
  collinearBetween(const Point& p, const Point& q, const Point& r)
  const;

  _ComparisonResult compareX(const Point& p, const Point& q) const;
  _ComparisonResult compareXy(const Point& p, const Point& q) const;
  _ComparisonResult compareY(const Point& p, const Point& q) const;
  BOOLEAN               xyEqual(const Point& p, const Point& q) const;

  _Orientation orientation(const Point& p,
                           const Point& q,
                           const Point& r) const;

protected:
  /// ARENA: `vRef`: vertex of the `_CompactContainer` of the triangulation; valid until it is
  /// erased.
  void remove1D(VertexHandle vRef);
  /// ARENA: `vRef`: vertex of the `_CompactContainer` of the triangulation; valid until it is
  /// erased.
  BOOLEAN testDimDown(VertexHandle vRef) const;

public:
  /// ARENA: `f1dRef`, `f2Ref`, `f3Ref`: face of the `_CompactContainer` of the triangulation; valid
  /// until it is erased.
  /// ARENA (return): face of the `_CompactContainer` of the triangulation; valid until it is
  /// erased.
  FaceHandle createFace(FaceHandle f1dRef, int i1,
                        FaceHandle f2Ref, int i2,
                        FaceHandle f3Ref, int i3);
  /// ARENA: `f1Ref`, `f2Ref`: face of the `_CompactContainer` of the triangulation; valid until it
  /// is erased.
  /// ARENA (return): face of the `_CompactContainer` of the triangulation; valid until it is
  /// erased.
  FaceHandle createFace(FaceHandle f1Ref, int i1,
                        FaceHandle f2Ref, int i2);
  /// ARENA: `fRef`: face of the `_CompactContainer` of the triangulation; valid until it is erased.
  /// ARENA: `vRef`: vertex of the `_CompactContainer` of the triangulation; valid until it is
  /// erased.
  /// ARENA (return): face of the `_CompactContainer` of the triangulation; valid until it is
  /// erased.
  FaceHandle createFace(FaceHandle fRef, int i, VertexHandle vRef);
  /// ARENA: `v1Ref`, `v2Ref`, `v3Ref`: vertex of the `_CompactContainer` of the triangulation;
  /// valid until it is erased.
  /// ARENA (return): face of the `_CompactContainer` of the triangulation; valid until it is
  /// erased.
  FaceHandle createFace(VertexHandle v1Ref, VertexHandle v2Ref,VertexHandle v3Ref);
  /// ARENA: `fRef`: face of the `_CompactContainer` of the triangulation; valid until it is erased.
  void deleteFace(FaceHandle fRef);
  /// ARENA: `vRef`: vertex of the `_CompactContainer` of the triangulation; valid until it is
  /// erased.
  void deleteVertex(VertexHandle vRef);

private:
  /// ARENA: `fRef`: face of the `_CompactContainer` of the triangulation; valid until it is erased.
  /// ARENA (return): vertex of the `_CompactContainer` of the triangulation; valid until it is
  /// erased.
  VertexHandle insertOutsideConvexHull1(const Point& p, FaceHandle fRef);
  /// ARENA: `fRef`: face of the `_CompactContainer` of the triangulation; valid until it is erased.
  /// ARENA (return): vertex of the `_CompactContainer` of the triangulation; valid until it is
  /// erased.
  VertexHandle insertOutsideConvexHull2(const Point& p, FaceHandle fRef);

public:
  /// ARENA (return): vertex of the `_CompactContainer` of the triangulation; valid until it is
  /// erased.
  VertexHandle starHole(const Point& p,
                        const ArrayList<Edge>& boundary,
                        const ArrayList<FaceHandle>& reusable);
};

#endif //CGAL_TRIANGULATION_2_H
