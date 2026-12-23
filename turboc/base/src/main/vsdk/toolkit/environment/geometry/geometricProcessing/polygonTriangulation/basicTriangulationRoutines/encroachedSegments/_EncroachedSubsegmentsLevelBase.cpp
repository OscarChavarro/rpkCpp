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
             const FaceHandle& fh,
             const int i) const
{
  const VertexHandle va = fh->vertex(tr. cw(i));
  const VertexHandle vb = fh->vertex(tr.ccw(i));

  const VertexHandle vi = fh->vertex(i);
  const VertexHandle mvi = tr.tds().mirrorVertex(fh, i);

  return ( !tr.isInfinite(vi) &&
           isEncroached(tr, va, vb, vi->point()) )
         ||
         ( !tr.isInfinite(mvi) &&
           isEncroached(tr, va, vb, mvi->point()) );
}

BOOLEAN
_DiametralCircleCriterion::
isEncroached(const _ConstrainedMesh& tr,
             const VertexHandle& va,
             const VertexHandle& vb) const
{
  FaceHandle fh = NULL;
  int i = 0;
  tr.isEdge(va, vb, fh, i);

  return isEncroached(tr, fh, i);
}

BOOLEAN
_DiametralCircleCriterion::
isEncroached(const _ConstrainedMesh& tr,
             const FaceHandle& fh,
             const int i,
             const Point& p) const
{
  return isEncroached(tr,
                      fh->vertex(tr. cw(i)),
                      fh->vertex(tr.ccw(i)),
                      p);
}

BOOLEAN
_DiametralCircleCriterion::
isEncroached(const _ConstrainedMesh&,
             const VertexHandle& va,
             const VertexHandle& vb,
             const Point& p) const
{
  return _PlanarPredicates::angle(va->point(), p, vb->point()) < 0;
}

_EncroachedSubsegmentsLevelBase::
_EncroachedSubsegmentsLevelBase(_ConstrainedMesh& tr,
                                const _EncroachmentCriterion& criterion,
                                _NullMesherLevel& previous)
  : Mesher(previous),
    Container(_IsAConstrainedEdge(tr)),
    constrainedTriangulation(tr), isAConstrainedEdge(tr),
    encroachmentCriterion(criterion), startVertex(NULL), endVertex(NULL),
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
    if((*ei).first->isConstrained((*ei).second) &&
       encroachmentCriterion.isEncroached(constrainedTriangulation, (*ei).first, (*ei).second) )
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

  const FaceHandle f = edge.first;
  const int i = edge.second;
  const VertexHandle va = f->vertex(_TriangulationCwCcw2::ccw(i));
  const VertexHandle vb = f->vertex(_TriangulationCwCcw2:: cw(i));

  zone.locatedFace = triangulationRefImpl().locate(p, zone.locateType,
                                                   zone.locatedIndex, edge.first);

  const FaceHandle n = f->neighbor(i);

  const BOOLEAN fDoesConflict = (zone.locateType == _Triangulation2::EDGE) ||
    triangulationRefImpl().testConflict(p, f);

  const BOOLEAN nDoesConflict = (zone.locateType == _Triangulation2::EDGE) ||
    triangulationRefImpl().testConflict(p, n);

  if(zone.locateType == _Triangulation2::VERTEX) {
    const VertexHandle v = zone.locatedFace->vertex(zone.locatedIndex);
    // restore the constrained Delaunay property by edge flips around v
    { // first: flip edges incident to v
      FaceHandle fh = v->face();
      const FaceHandle start = fh;
      do {
        int i = _TriangulationCwCcw2::cw(fh->index(v));
        VertexHandle w = fh->vertex(_TriangulationCwCcw2::cw(i));
        if(w == va || w == vb) {
          // do not flip the edges [va, v] and [vb, v]
          break;
        }
        if(isFlippable(fh, i)) {
          triangulationRefImpl().flip(fh, i);
          zone.edgesToFlip.add(Edge(fh, i));
          fh = fh->neighbor(i);
          i = _TriangulationCwCcw2::cw(fh->index(v));
        }
        fh = fh->neighbor(i);
      } while(fh != start);
    }
    // then collect the conflict zone by a BFS, trying to flip edges around v
    ArrayDeque<_HandlePair<_DelaunayMeshFaceBase2*, int> > edgesToFlip;
    FaceCirculator circ = triangulationRefImpl().incidentFaces(v), done(circ);
    do {
      zone.faces.add(circ);
      const int i = circ->index(v);
      if(isFlippable(circ, i)) {
        edgesToFlip.push(Edge(circ, i));
      } else {
        zone.boundaryEdges.add(Edge(circ, i));
      }
    } while(++circ != done);

    while(!edgesToFlip.isEmpty()) {
      const Edge edgeToFlip = edgesToFlip.peekFirst();
      const FaceHandle f = edgeToFlip.first;
      const int i = edgeToFlip.second;

      const FaceHandle n = f->neighbor(i);
      zone.faces.add(n);
      triangulationRefImpl().flip(f, i);
      zone.edgesToFlip.add(Edge(f, i));
      if(!isFlippable(f, i)) {
        edgesToFlip.pop();
      } else {
        zone.boundaryEdges.add(Edge(f, i));
      }

      const int ni = n->index(f->vertex(i));
      if(isFlippable(n, ni)) {
        edgesToFlip.push(Edge(n, ni));
      } else {
        zone.boundaryEdges.add(Edge(n, ni));
      }
    }
    for(long k = zone.edgesToFlip.size() - 1; k >= 0; --k)
    {
      const FaceHandle f = zone.edgesToFlip.get(k).first;
      const int i = zone.edgesToFlip.get(k).second;
      int newI = i;
      for(int turn = 0; turn < 3 + 8; ++turn) {
        newI = _TriangulationCwCcw2::ccw(newI);
        triangulationRefImpl().flip(f, newI);
      }
    }
    return zone;
  }

  if(!fDoesConflict && !nDoesConflict) {
    return zone;
  }

  if(fDoesConflict) {
     zone.faces.add(f);
  }

  const int ni = triangulationRefImpl().tds().mirrorIndex(f, i);

  if(nDoesConflict) {
     zone.faces.add(n);
     if(!fDoesConflict) {
       zone.boundaryEdges.add(Edge(f, i));
     }
  } else {
    zone.boundaryEdges.add(Edge(n, ni));
  }

  if(fDoesConflict) {
    triangulationRefImpl().propagateConflicts(p,f,_TriangulationCwCcw2::ccw(i),zone.faces,zone.boundaryEdges);
    triangulationRefImpl().propagateConflicts(p,f,_TriangulationCwCcw2:: cw(i),zone.faces,zone.boundaryEdges);
  }

  if(nDoesConflict) {
    triangulationRefImpl().propagateConflicts(p,n,_TriangulationCwCcw2::ccw(ni),zone.faces,zone.boundaryEdges);
    triangulationRefImpl().propagateConflicts(p,n,_TriangulationCwCcw2:: cw(ni),zone.faces,zone.boundaryEdges);
  }
  return zone;
}

_EncroachedSubsegmentsLevelBase::VertexHandle
_EncroachedSubsegmentsLevelBase::
insertImpl(const Point& p, Zone& zone)
{
  if( zone.locateType == _Triangulation2::VERTEX ) {
    for(long k = 0; k < zone.edgesToFlip.size(); ++k) {
      const Edge& edgeToFlip = zone.edgesToFlip.get(k);
      triangulationRefImpl().flip(edgeToFlip.first, edgeToFlip.second);
    }
    return zone.locatedFace->vertex(zone.locatedIndex);
  }
  VertexHandle v = triangulationRefImpl().starHole(p, zone.boundaryEdges, zone.faces);
  return v;
}

_EncroachedSubsegmentsLevelBase::Point
_EncroachedSubsegmentsLevelBase::
refinementPointImpl(const Edge& edge)
{
  startVertex = edge.first->vertex(constrainedTriangulation.cw (edge.second));
  endVertex = edge.first->vertex(constrainedTriangulation.ccw(edge.second));

  Point p = _PlanarConstructions::midpoint(startVertex->point(), endVertex->point());

  return maybeSnapToExistingVertex(edge, p);
}

_EncroachedSubsegmentsLevelBase::EncroachingVertex
_EncroachedSubsegmentsLevelBase::
getClosestEncroachingVertex(Edge e) const
{
  EncroachingVertex result((VertexHandle)NULL, 0);
  _DiametralCircleCriterion diametralCircleCriterion;

  for(int i = 0; i < 2; ++i, e = constrainedTriangulation.mirrorEdge(e)) {
    const FaceHandle c = e.first;
    const int index = e.second;
    if(constrainedTriangulation.isInfinite(c))
      continue;
    VertexHandle v = c->vertex(index);
    Point p = v->point();
    if(!diametralCircleCriterion.isEncroached(constrainedTriangulation, c, index, p))
      continue;
    VertexHandle va = e.first->vertex(constrainedTriangulation.cw (e.second));
    VertexHandle vb = e.first->vertex(constrainedTriangulation.ccw(e.second));
    const _PlanarSegment ab(va->point(), vb->point());
    const double heightSquared = _PlanarConstructions::squaredDistance(p, ab);
    if(result.vertex == NULL || heightSquared < result.squaredDistance) {
      result = EncroachingVertex(c->vertex(index), heightSquared);
    }
  }
  return result;
}

_EncroachedSubsegmentsLevelBase::Point
_EncroachedSubsegmentsLevelBase::
maybeSnapToExistingVertex(const Edge& edge, Point p) const
{
  {
    VertexHandle va = edge.first->vertex(constrainedTriangulation.cw (edge.second));
    VertexHandle vb = edge.first->vertex(constrainedTriangulation.ccw(edge.second));

    const EncroachingVertex closestEncroachingVertex = getClosestEncroachingVertex(edge);
    if(closestEncroachingVertex.vertex == NULL) {
      return p;
    }
    const double edgeLengthSquared = _PlanarConstructions::squaredDistance(va->point(), vb->point());
    if(closestEncroachingVertex.squaredDistance * 10000 > edgeLengthSquared) {
      return p;
    }

    // here, the angle is smaller than approx 0.5 degree, and the distance is very small
    // so we consider that the point is aligned with ab

    _PlanarBox box(closestEncroachingVertex.vertex->point());
    box.dilate(4);
    if(_PlanarPredicates::intersects(box, _PlanarSegment(va->point(), vb->point())))
    {
      p = closestEncroachingVertex.vertex->point();
      return p;
    }
  }
  return p;
}

void
_EncroachedSubsegmentsLevelBase::
afterInsertionImpl(const VertexHandle& v)
{
  // @todo Perhaps we should remove destroyed edges too.
  // @warning This code has been rewritten!

  FaceCirculator fc = constrainedTriangulation.incidentFaces(v), fcbegin(fc);
  if( fc.isEmpty() ) return;

  do {
    const int i = fc->index(v);
    if( fc->isConstrained(i) &&
        encroachmentCriterion.isEncroached(constrainedTriangulation, (FaceHandle)fc, i) )
      addEncroachedSubsegment(Edge(fc, i));
    ++fc;
  } while( fc != fcbegin );

  FaceHandle fh = NULL;
  int index = 0; // Avoids a warning.
                 // We know that isEdge must return true, and isEdge will assign something to index
                 // but the compiler does not so it will issue a maybe-uninitialized warning

  constrainedTriangulation.isEdge(startVertex, v, fh, index);

  fh->setConstraint(index, TRUE);
  fh->neighbor(index)->setConstraint(triangulationRefImpl().tds().mirrorIndex(fh, index), TRUE);

  constrainedTriangulation.isEdge(endVertex, v, fh, index);

  fh->setConstraint(index, TRUE);
  fh->neighbor(index)->setConstraint(triangulationRefImpl().tds().mirrorIndex(fh, index), TRUE);

  if(encroachmentCriterion.isEncroached(constrainedTriangulation, startVertex, v))
    addEncroachedSubsegment(startVertex, v);

  if(encroachmentCriterion.isEncroached(constrainedTriangulation, endVertex, v))
    addEncroachedSubsegment(endVertex, v);
}
