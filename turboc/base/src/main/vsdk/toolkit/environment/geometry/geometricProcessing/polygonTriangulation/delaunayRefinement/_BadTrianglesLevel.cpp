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

#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/delaunayRefinement/_BadTrianglesLevel.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/planar/_PlanarBox.h"

_BadTrianglesLevelBase::
_BadTrianglesLevelBase(_ConstrainedMesh& t, Criteria& initialCriteria, Previous& prev)
  : Mesher(prev), TriangulationTraits(t), criteria(initialCriteria), previous(prev),
    currentBadness(GOOD)
{
}

void
_BadTrianglesLevelBase::
scanTriangulationImpl()
{
  badTriangles.clear();

  for(_Triangulation2::FiniteFacesIterator fit =
        triangulationRefImpl().finiteFacesBegin();
      fit != triangulationRefImpl().finiteFacesEnd();
      ++fit)
  {
    if( fit->isInDomain() )
      {
        Quality q;
        _TriangleBadness badness = isBad((FaceHandle)fit, q);
        if( badness != GOOD )
          pushInBadTriangles((FaceHandle)fit, q);
      }
  }
}

_BadTrianglesLevelBase::Zone
_BadTrianglesLevelBase::
conflictsZoneImpl(const Point& p, const FaceHandle& fhRef)
{
  Zone zone;

  _Triangulation2::LocateType locateType = _Triangulation2::FACE;
  int locatedIndex = 0;
  zone.setLocatedFace(triangulationRefImpl().locate(p, locateType, locatedIndex, fhRef));
  zone.setLocateType(locateType);
  zone.setLocatedIndex(locatedIndex);

  zone.setParentFace(fhRef);

  triangulationRefImpl().
    getConflictsAndBoundary(p,
                            zone.getFaces(),
                            zone.getBoundaryEdges(),
                            fhRef
                            );
  return zone;
}

_BadTrianglesLevelBase::FaceHandle
_BadTrianglesLevelBase::
getNextElementImpl()
{
  /// ARENA: face of the `_CompactContainer` of the triangulation; valid until it is erased.
  FaceHandle fhRef = badTriangles.front();
  currentBadness = isBad(badTriangles.frontQuality());

  return fhRef;
}

void
_BadTrianglesLevelBase::
beforeInsertionImpl(const FaceHandle&, const Point&,
                    Zone& zone)
{
  /** @todo Perhaps this function is useless. */
  for(long i = 0; i < zone.getFaces().size(); ++i)
    {
      /// ARENA: face of the `_CompactContainer` of the triangulation; valid until it is erased.
      const FaceHandle fhRef = zone.getFaces().get(i);
      if(fhRef->isInDomain() )
        removeBadTriangle(fhRef);
      if(zone.getLocateType() != _Triangulation2::VERTEX) {
        fhRef->setInDomain(FALSE);
      }
    }
}

_BadTrianglesLevelBase::VertexHandle
_BadTrianglesLevelBase::
insertImpl(const Point& p, Zone& zone)
{
  if( zone.getLocateType() == _Triangulation2::VERTEX )
    return zone.getLocatedFace()->vertex(zone.getLocatedIndex());
  /// ARENA: vertex of the `_CompactContainer` of the triangulation; valid until it is erased.
  VertexHandle vRef = triangulationRefImpl().
    starHole(p, zone.getBoundaryEdges(), zone.getFaces());
  return vRef;
}

void
_BadTrianglesLevelBase::
afterInsertionImpl(const VertexHandle& vRef)
{
  _TriangulationDsFaceCirculator2 fc =
    triangulationRefImpl().incidentFaces(vRef), fcbegin(fc);
  do {
    fc->setInDomain(TRUE);
  } while (++fc != fcbegin);
  computeNewBadTriangles(vRef);
}

// --- PRIVATE MEMBER FUNCTIONS ---

void
_BadTrianglesLevelBase::
pushInBadTriangles(FaceHandle fhRef, const Quality& q)
{
  badTriangles.insert(fhRef, q);
}

void
_BadTrianglesLevelBase::
removeBadTriangle(FaceHandle fhRef)
{
  badTriangles.erase(fhRef);
}

/**
 * Tests the new triangles, that are the ones incident to the new vertex: lines 50, 54 and 55 of the
 * subroutine NewVertex in figure [SHEW2002].39. With respect to the article, current implementation
 * adds an extra check: the triangles that are as small as the rounding errors are accepted.
 */
void
_BadTrianglesLevelBase::
computeNewBadTriangles(VertexHandle vRef)
{
  _TriangulationDsFaceCirculator2 fc = triangulationRefImpl().incidentFaces(vRef), fcbegin(fc);
  do {
    if(!triangulationRefImpl().isInfinite(fc))
      if( fc->isInDomain() )
        {
          Quality q;
          _TriangleBadness badness = isBad((FaceHandle)fc, q);
          if( badness != GOOD ) {
            _PlanarBox box(fc->vertex(0)->point());
            box.include(fc->vertex(1)->point());
            box.include(fc->vertex(2)->point());
            if(box.isWithin(4)) {
              continue;
            }
            pushInBadTriangles((FaceHandle)fc, q);
          }
        }
  } while(++fc!=fcbegin);
}

void
_BadTrianglesLevelBase::
computeNewBadTriangles(const Zone::Faces& faces)
{
  for(long i = 0; i < faces.size(); ++i) {
    /// ARENA: face of the `_CompactContainer` of the triangulation; valid until it is erased.
    const FaceHandle fhRef = faces.get(i);
    if(!triangulationRefImpl().isInfinite(fhRef)) {
      if(fhRef->isInDomain()) {
        Quality q;
        _TriangleBadness badness = isBad(fhRef, q);
        if(badness != GOOD)
          pushInBadTriangles(fhRef, q);
      }
    }
  }
}

_TriangleBadness
_BadTrianglesLevelBase::
isBad(const FaceHandle fRef, Quality& q) const
{
  const _DelaunayMeshSizeCriteria2::IsBad isBadObject(criteria.isBadObject());
  return isBadObject(fRef, q);
}

_TriangleBadness
_BadTrianglesLevelBase::
isBad(Quality q) const
{
  const _DelaunayMeshSizeCriteria2::IsBad isBadObject(criteria.isBadObject());
  return isBadObject(q);
}
