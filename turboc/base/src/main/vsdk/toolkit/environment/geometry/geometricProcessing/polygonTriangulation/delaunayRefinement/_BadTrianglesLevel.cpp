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
conflictsZoneImpl(const Point& p, const FaceHandle& fh)
{
  Zone zone;

  zone.locatedFace = triangulationRefImpl().locate(p, zone.locateType, zone.locatedIndex, fh);

  zone.parentFace = fh;

  triangulationRefImpl().
    getConflictsAndBoundary(p,
                            zone.faces,
                            zone.boundaryEdges,
                            fh
                            );
  return zone;
}

_BadTrianglesLevelBase::FaceHandle
_BadTrianglesLevelBase::
getNextElementImpl()
{
  FaceHandle fh = badTriangles.front();
  currentBadness = isBad(badTriangles.frontQuality());

  return fh;
}

void
_BadTrianglesLevelBase::
beforeInsertionImpl(const FaceHandle&, const Point&,
                    Zone& zone)
{
  /** @todo Perhaps this function is useless. */
  for(long i = 0; i < zone.faces.size(); ++i)
    {
      const FaceHandle fh = zone.faces.get(i);
      if(fh->isInDomain() )
        removeBadTriangle(fh);
      if(zone.locateType != _Triangulation2::VERTEX) {
        fh->setInDomain(FALSE);
      }
    }
}

_BadTrianglesLevelBase::VertexHandle
_BadTrianglesLevelBase::
insertImpl(const Point& p, Zone& zone)
{
  if( zone.locateType == _Triangulation2::VERTEX )
    return zone.locatedFace->vertex(zone.locatedIndex);
  VertexHandle v = triangulationRefImpl().
    starHole(p, zone.boundaryEdges, zone.faces);
  return v;
}

void
_BadTrianglesLevelBase::
afterInsertionImpl(const VertexHandle& v)
{
  _TriangulationDsFaceCirculator2 fc =
    triangulationRefImpl().incidentFaces(v), fcbegin(fc);
  do {
    fc->setInDomain(TRUE);
  } while (++fc != fcbegin);
  computeNewBadTriangles(v);
}

// --- PRIVATE MEMBER FUNCTIONS ---

void
_BadTrianglesLevelBase::
pushInBadTriangles(FaceHandle fh, const Quality& q)
{
  badTriangles.insert(fh, q);
}

void
_BadTrianglesLevelBase::
removeBadTriangle(FaceHandle fh)
{
  badTriangles.erase(fh);
}

/**
 * Tests the new triangles, that are the ones incident to the new vertex: lines 50, 54 and 55 of the
 * subroutine NewVertex in figure [SHEW2002].39. With respect to the article, current implementation
 * adds an extra check: the triangles that are as small as the rounding errors are accepted.
 */
void
_BadTrianglesLevelBase::
computeNewBadTriangles(VertexHandle v)
{
  _TriangulationDsFaceCirculator2 fc = triangulationRefImpl().incidentFaces(v), fcbegin(fc);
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
    const FaceHandle fh = faces.get(i);
    if(!triangulationRefImpl().isInfinite(fh)) {
      if(fh->isInDomain()) {
        Quality q;
        _TriangleBadness badness = isBad(fh, q);
        if(badness != GOOD)
          pushInBadTriangles(fh, q);
      }
    }
  }
}

_TriangleBadness
_BadTrianglesLevelBase::
isBad(const FaceHandle f, Quality& q) const
{
  const _DelaunayMeshSizeCriteria2::IsBad isBadObject(criteria.isBadObject());
  return isBadObject(f, q);
}

_TriangleBadness
_BadTrianglesLevelBase::
isBad(Quality q) const
{
  const _DelaunayMeshSizeCriteria2::IsBad isBadObject(criteria.isBadObject());
  return isBadObject(q);
}
