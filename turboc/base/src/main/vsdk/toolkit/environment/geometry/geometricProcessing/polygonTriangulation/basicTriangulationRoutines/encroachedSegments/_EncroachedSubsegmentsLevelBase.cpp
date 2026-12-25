// Copyright (c) 2004-2006  INRIA Sophia-Antipolis (France).
// All rights reserved.
//
// This file is part of CGAL (www.cgal.org).
//
// $URL$
// $Id$
// SPDX-License-Identifier: GPL-3.0-or-later OR LicenseRef-Commercial
//
//
// Author(s)     : Laurent RINEAU
// References:
// [RUPP1995] Ruppert, J. "A Delaunay Refinement Algorithm for Quality
//     2-Dimensional Mesh Generation". Journal of Algorithms 18(3), 1995,
//     pp. 548-585.
// [SHEW2002] Shewchuk, J. R. "Delaunay Refinement Algorithms for Triangular
//     Mesh Generation". Computational Geometry 22(1-3), 2002, pp. 21-74.
// [RINE2007] Rineau, L. and Yvinec, M. "A generic software design for Delaunay
//     refinement meshing". Computational Geometry 38(1-2), 2007, pp. 100-110.

#include "java/util/ArrayDeque.h"
#include "vsdk/toolkit/common/VSDKFatalException.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/encroachedSegments/_EncroachedSubsegmentsLevelBase.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/planar/_PlanarBox.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/planar/_PlanarConstructions.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/planar/_PlanarPredicates.h"

BOOLEAN
_EncroachmentCriterion::
isEncroached(const _ConstrainedMesh&,
             const FaceHandle&,
             const int,
             const Point&) const
{
  throw VSDKFatalException(
    "_EncroachmentCriterion::isEncroached(): "
    "the criterion does not test other points than the vertices!");
}

BOOLEAN
_DiametralCircleCriterion::
isEncroached(const _ConstrainedMesh& tr,
             const FaceHandle& fhRef,
             const int i) const
{
  /// ARENA: vertex of the `_CompactContainer` of the triangulation; valid until it is erased.
  const VertexHandle vaRef = fhRef->vertex(tr. cw(i));
  /// ARENA: vertex of the `_CompactContainer` of the triangulation; valid until it is erased.
  const VertexHandle vbRef = fhRef->vertex(tr.ccw(i));

  /// ARENA: vertex of the `_CompactContainer` of the triangulation; valid until it is erased.
  const VertexHandle viRef = fhRef->vertex(i);
  /// ARENA: vertex of the `_CompactContainer` of the triangulation; valid until it is erased.
  const VertexHandle mviRef = tr.tds().mirrorVertex(fhRef, i);

  return ( !tr.isInfinite(viRef) &&
           isEncroached(tr, vaRef, vbRef, viRef->point()) )
         ||
         ( !tr.isInfinite(mviRef) &&
           isEncroached(tr, vaRef, vbRef, mviRef->point()) );
}

BOOLEAN
_DiametralCircleCriterion::
isEncroached(const _ConstrainedMesh& tr,
             const VertexHandle& vaRef,
             const VertexHandle& vbRef) const
{
  /// ARENA: face of the `_CompactContainer` of the triangulation; valid until it is erased.
  FaceHandle fhRef = NULL;
  int i = 0;
  tr.isEdge(vaRef, vbRef, fhRef, i);

  return isEncroached(tr, fhRef, i);
}

BOOLEAN
_DiametralCircleCriterion::
isEncroached(const _ConstrainedMesh& tr,
             const FaceHandle& fhRef,
             const int i,
             const Point& p) const
{
  return isEncroached(tr,
                      fhRef->vertex(tr. cw(i)),
                      fhRef->vertex(tr.ccw(i)),
                      p);
}

BOOLEAN
_DiametralCircleCriterion::
isEncroached(const _ConstrainedMesh&,
             const VertexHandle& vaRef,
             const VertexHandle& vbRef,
             const Point& p) const
{
  return _PlanarPredicates::angle(vaRef->point(), p, vbRef->point()) < 0;
}

_EncroachedSubsegmentsLevelBase::
_EncroachedSubsegmentsLevelBase(_ConstrainedMesh& tr,
                                const _EncroachmentCriterion& criterion,
                                _NullMesherLevel& previous)
  : Mesher(previous),
    Container(_IsAConstrainedEdge(tr)),
    constrainedTriangulation(tr), isAConstrainedEdge(tr),
    encroachmentCriterion(criterion), startVertexRef(NULL), endVertexRef(NULL),
    isTriangleOversized(FALSE)
{
}

void
_EncroachedSubsegmentsLevelBase::
scanSubsegments()
{
  if(constrainedTriangulation.dimension() < 2)
    return;

  // general case (no constraint hierarchy)

  for(FiniteEdgesIterator ei = constrainedTriangulation.finiteEdgesBegin();
      ei != constrainedTriangulation.finiteEdgesEnd();
      ++ei)
  {
    if((*ei).getFirst()->isConstrained((*ei).getSecond()) &&
       encroachmentCriterion.isEncroached(constrainedTriangulation, (*ei).getFirst(), (*ei).getSecond()) )
    {
      addEncroachedSubsegment(*ei);
    }
  }
}

void
_EncroachedSubsegmentsLevelBase::
setTriangleOversized(BOOLEAN b)
{
  isTriangleOversized = b; // used in _EncroachedSubsegmentsLevelBaseWithClusters
}

_EncroachedSubsegmentsLevelBase::Zone
_EncroachedSubsegmentsLevelBase::
conflictsZoneImpl(const Point& p, const Edge& edge)
{
  Zone zone;

  /// ARENA: face of the `_CompactContainer` of the triangulation; valid until it is erased.
  const FaceHandle fRef = edge.getFirst();
  const int i = edge.getSecond();
  /// ARENA: vertex of the `_CompactContainer` of the triangulation; valid until it is erased.
  const VertexHandle vaRef = fRef->vertex(_TriangulationCwCcw2::ccw(i));
  /// ARENA: vertex of the `_CompactContainer` of the triangulation; valid until it is erased.
  const VertexHandle vbRef = fRef->vertex(_TriangulationCwCcw2:: cw(i));

  _Triangulation2::LocateType locateType = _Triangulation2::FACE;
  int locatedIndex = 0;
  zone.setLocatedFace(triangulationRefImpl().locate(p, locateType, locatedIndex, edge.getFirst()));
  zone.setLocateType(locateType);
  zone.setLocatedIndex(locatedIndex);

  /// ARENA: face of the `_CompactContainer` of the triangulation; valid until it is erased.
  const FaceHandle nRef = fRef->neighbor(i);

  const BOOLEAN fDoesConflict = (zone.getLocateType() == _Triangulation2::EDGE) ||
    triangulationRefImpl().testConflict(p, fRef);

  const BOOLEAN nDoesConflict = (zone.getLocateType() == _Triangulation2::EDGE) ||
    triangulationRefImpl().testConflict(p, nRef);

  if(zone.getLocateType() == _Triangulation2::VERTEX) {
    /// ARENA: vertex of the `_CompactContainer` of the triangulation; valid until it is erased.
    const VertexHandle vRef = zone.getLocatedFace()->vertex(zone.getLocatedIndex());
    // restore the constrained Delaunay property by edge flips around v
    { // first: flip edges incident to v
      /// ARENA: face of the `_CompactContainer` of the triangulation; valid until it is erased.
      FaceHandle fhRef = vRef->face();
      /// ARENA: face of the `_CompactContainer` of the triangulation; valid until it is erased.
      const FaceHandle startRef = fhRef;
      do {
        int i = _TriangulationCwCcw2::cw(fhRef->index(vRef));
        /// ARENA: vertex of the `_CompactContainer` of the triangulation; valid until it is erased.
        VertexHandle wRef = fhRef->vertex(_TriangulationCwCcw2::cw(i));
        if(wRef == vaRef || wRef == vbRef) {
          // do not flip the edges [va, v] and [vb, v]
          break;
        }
        if(isFlippable(fhRef, i)) {
          triangulationRefImpl().flip(fhRef, i);
          zone.getEdgesToFlip().add(Edge(fhRef, i));
          fhRef = fhRef->neighbor(i);
          i = _TriangulationCwCcw2::cw(fhRef->index(vRef));
        }
        fhRef = fhRef->neighbor(i);
      } while(fhRef != startRef);
    }
    // then collect the conflict zone by a BFS, trying to flip edges around v
    ArrayDeque<_HandlePair<_DelaunayMeshFaceBase2*, int> > edgesToFlip;
    FaceCirculator circ = triangulationRefImpl().incidentFaces(vRef), done(circ);
    do {
      zone.getFaces().add(circ);
      const int i = circ->index(vRef);
      if(isFlippable(circ, i)) {
        edgesToFlip.push(Edge(circ, i));
      } else {
        zone.getBoundaryEdges().add(Edge(circ, i));
      }
    } while(++circ != done);

    while(!edgesToFlip.isEmpty()) {
      const Edge edgeToFlip = edgesToFlip.peekFirst();
      /// ARENA: face of the `_CompactContainer` of the triangulation; valid until it is erased.
      const FaceHandle fRef = edgeToFlip.getFirst();
      const int i = edgeToFlip.getSecond();

      /// ARENA: face of the `_CompactContainer` of the triangulation; valid until it is erased.
      const FaceHandle nRef = fRef->neighbor(i);
      zone.getFaces().add(nRef);
      triangulationRefImpl().flip(fRef, i);
      zone.getEdgesToFlip().add(Edge(fRef, i));
      if(!isFlippable(fRef, i)) {
        edgesToFlip.pop();
      } else {
        zone.getBoundaryEdges().add(Edge(fRef, i));
      }

      const int ni = nRef->index(fRef->vertex(i));
      if(isFlippable(nRef, ni)) {
        edgesToFlip.push(Edge(nRef, ni));
      } else {
        zone.getBoundaryEdges().add(Edge(nRef, ni));
      }
    }
    for(long k = zone.getEdgesToFlip().size() - 1; k >= 0; --k)
    {
      /// ARENA: face of the `_CompactContainer` of the triangulation; valid until it is erased.
      const FaceHandle fRef = zone.getEdgesToFlip().get(k).getFirst();
      const int i = zone.getEdgesToFlip().get(k).getSecond();
      int newI = i;
      for(int turn = 0; turn < 3 + 8; ++turn) {
        newI = _TriangulationCwCcw2::ccw(newI);
        triangulationRefImpl().flip(fRef, newI);
      }
    }
    return zone;
  }

  if(!fDoesConflict && !nDoesConflict) {
    return zone;
  }

  if(fDoesConflict) {
     zone.getFaces().add(fRef);
  }

  const int ni = triangulationRefImpl().tds().mirrorIndex(fRef, i);

  if(nDoesConflict) {
     zone.getFaces().add(nRef);
     if(!fDoesConflict) {
       zone.getBoundaryEdges().add(Edge(fRef, i));
     }
  } else {
    zone.getBoundaryEdges().add(Edge(nRef, ni));
  }

  if(fDoesConflict) {
    triangulationRefImpl().propagateConflicts(p,fRef,_TriangulationCwCcw2::ccw(i),zone.getFaces(),zone.getBoundaryEdges());
    triangulationRefImpl().propagateConflicts(p,fRef,_TriangulationCwCcw2:: cw(i),zone.getFaces(),zone.getBoundaryEdges());
  }

  if(nDoesConflict) {
    triangulationRefImpl().propagateConflicts(p,nRef,_TriangulationCwCcw2::ccw(ni),zone.getFaces(),zone.getBoundaryEdges());
    triangulationRefImpl().propagateConflicts(p,nRef,_TriangulationCwCcw2:: cw(ni),zone.getFaces(),zone.getBoundaryEdges());
  }
  return zone;
}

_EncroachedSubsegmentsLevelBase::VertexHandle
_EncroachedSubsegmentsLevelBase::
insertImpl(const Point& p, Zone& zone)
{
  if( zone.getLocateType() == _Triangulation2::VERTEX ) {
    for(long k = 0; k < zone.getEdgesToFlip().size(); ++k) {
      const Edge& edgeToFlip = zone.getEdgesToFlip().get(k);
      triangulationRefImpl().flip(edgeToFlip.getFirst(), edgeToFlip.getSecond());
    }
    return zone.getLocatedFace()->vertex(zone.getLocatedIndex());
  }
  /// ARENA: vertex of the `_CompactContainer` of the triangulation; valid until it is erased.
  VertexHandle vRef = triangulationRefImpl().starHole(p, zone.getBoundaryEdges(), zone.getFaces());
  return vRef;
}

_EncroachedSubsegmentsLevelBase::Point
_EncroachedSubsegmentsLevelBase::
refinementPointImpl(const Edge& edge)
{
  startVertexRef = edge.getFirst()->vertex(constrainedTriangulation.cw (edge.getSecond()));
  endVertexRef = edge.getFirst()->vertex(constrainedTriangulation.ccw(edge.getSecond()));

  Point p = _PlanarConstructions::midpoint(startVertexRef->point(), endVertexRef->point());

  return maybeSnapToExistingVertex(edge, p);
}

_EncroachedSubsegmentsLevelBase::EncroachingVertex
_EncroachedSubsegmentsLevelBase::
getClosestEncroachingVertex(Edge e) const
{
  EncroachingVertex result((VertexHandle)NULL, 0);
  _DiametralCircleCriterion diametralCircleCriterion;

  for(int i = 0; i < 2; ++i, e = constrainedTriangulation.mirrorEdge(e)) {
    /// ARENA: face of the `_CompactContainer` of the triangulation; valid until it is erased.
    const FaceHandle cRef = e.getFirst();
    const int index = e.getSecond();
    if(constrainedTriangulation.isInfinite(cRef))
      continue;
    /// ARENA: vertex of the `_CompactContainer` of the triangulation; valid until it is erased.
    VertexHandle vRef = cRef->vertex(index);
    Point p = vRef->point();
    if(!diametralCircleCriterion.isEncroached(constrainedTriangulation, cRef, index, p))
      continue;
    /// ARENA: vertex of the `_CompactContainer` of the triangulation; valid until it is erased.
    VertexHandle vaRef = e.getFirst()->vertex(constrainedTriangulation.cw (e.getSecond()));
    /// ARENA: vertex of the `_CompactContainer` of the triangulation; valid until it is erased.
    VertexHandle vbRef = e.getFirst()->vertex(constrainedTriangulation.ccw(e.getSecond()));
    const _PlanarSegment ab(vaRef->point(), vbRef->point());
    const double heightSquared = _PlanarConstructions::squaredDistance(p, ab);
    if(result.getVertex() == NULL || heightSquared < result.getSquaredDistance()) {
      result = EncroachingVertex(cRef->vertex(index), heightSquared);
    }
  }
  return result;
}

_EncroachedSubsegmentsLevelBase::Point
_EncroachedSubsegmentsLevelBase::
maybeSnapToExistingVertex(const Edge& edge, Point p) const
{
  {
    /// ARENA: vertex of the `_CompactContainer` of the triangulation; valid until it is erased.
    VertexHandle vaRef = edge.getFirst()->vertex(constrainedTriangulation.cw (edge.getSecond()));
    /// ARENA: vertex of the `_CompactContainer` of the triangulation; valid until it is erased.
    VertexHandle vbRef = edge.getFirst()->vertex(constrainedTriangulation.ccw(edge.getSecond()));

    const EncroachingVertex closestEncroachingVertex = getClosestEncroachingVertex(edge);
    if(closestEncroachingVertex.getVertex() == NULL) {
      return p;
    }
    const double edgeLengthSquared = _PlanarConstructions::squaredDistance(vaRef->point(), vbRef->point());
    if(closestEncroachingVertex.getSquaredDistance() * 10000 > edgeLengthSquared) {
      return p;
    }

    // here, the angle is smaller than approx 0.5 degree, and the distance is very small
    // so we consider that the point is aligned with ab

    _PlanarBox box(closestEncroachingVertex.getVertex()->point());
    box.dilate(4);
    if(_PlanarPredicates::intersects(box, _PlanarSegment(vaRef->point(), vbRef->point())))
    {
      p = closestEncroachingVertex.getVertex()->point();
      return p;
    }
  }
  return p;
}

void
_EncroachedSubsegmentsLevelBase::
afterInsertionImpl(const VertexHandle& vRef)
{
  // @todo Perhaps we should remove destroyed edges too.
  // @warning This code has been rewritten!

  FaceCirculator fc = constrainedTriangulation.incidentFaces(vRef), fcbegin(fc);
  if( fc.isEmpty() ) return;

  do {
    const int i = fc->index(vRef);
    if( fc->isConstrained(i) &&
        encroachmentCriterion.isEncroached(constrainedTriangulation, (FaceHandle)fc, i) )
      addEncroachedSubsegment(Edge(fc, i));
    ++fc;
  } while( fc != fcbegin );

  /// ARENA: face of the `_CompactContainer` of the triangulation; valid until it is erased.
  FaceHandle fhRef = NULL;
  int index = 0; // Avoids a warning.
                 // We know that isEdge must return true, and isEdge will assign something to index
                 // but the compiler does not so it will issue a maybe-uninitialized warning

  constrainedTriangulation.isEdge(startVertexRef, vRef, fhRef, index);

  fhRef->setConstraint(index, TRUE);
  fhRef->neighbor(index)->setConstraint(triangulationRefImpl().tds().mirrorIndex(fhRef, index), TRUE);

  constrainedTriangulation.isEdge(endVertexRef, vRef, fhRef, index);

  fhRef->setConstraint(index, TRUE);
  fhRef->neighbor(index)->setConstraint(triangulationRefImpl().tds().mirrorIndex(fhRef, index), TRUE);

  if(encroachmentCriterion.isEncroached(constrainedTriangulation, startVertexRef, vRef))
    addEncroachedSubsegment(startVertexRef, vRef);

  if(encroachmentCriterion.isEncroached(constrainedTriangulation, endVertexRef, vRef))
    addEncroachedSubsegment(endVertexRef, vRef);
}
