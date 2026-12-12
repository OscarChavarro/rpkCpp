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

#ifndef CGAL_BAD_TRIANGLES_LEVEL_H
#define CGAL_BAD_TRIANGLES_LEVEL_H

#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/planar/_PlanarBox.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/planar/_PlanarPredicates.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/delaunayRefinement/_BadTriangleQueue.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/delaunayRefinement/_TriangleBadness.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/delaunayRefinement/_NoAfterNoInsertion.h"

/**
 * Base of the second level of the refinement: the faces that do not satisfy the criteria. It is the
 * level Facets_level_2 of section [RINE2007].4.1, with the primitive methods of section
 * [RINE2007].3.1 (see `_MesherLevel`).
 *
 * It is the rule that splits the skinny triangles in the algorithm DelaunayRefine of section
 * [RUPP1995].2: the triangle is split at its circumcenter (SplitTri), unless that point encroaches
 * upon some segments, and then they are split instead. The test of the circumcenter is in the level
 * of the edges (`_EncroachedSubsegmentsLevelBaseWithClusters::checkRefinementPointImpl`).
 *
 * The faces that are large are also split, as proposed in section [RUPP1995].6.
 *
 * Previous is the whole previous subsegmentsLevel.
 */
template <typename Tr, typename Criteria, typename Previous>
class _BadTrianglesLevelBase :
    public _TriangulationMesherLevelTraits2<Tr>,
    public _NoOwnRefinementPointCheck,
    public _NoAfterNoInsertion
{
  typedef typename Tr::VertexHandle        VertexHandle;
  typedef typename Tr::FaceHandle          FaceHandle;

  typedef typename Tr::Point                  Point;

  typedef _TriangulationMesherLevelTraits2<Tr> TriangulationTraits;
  typedef typename TriangulationTraits::Zone Zone;

public:
  using _TriangulationMesherLevelTraits2<Tr>::triangulationRefImpl;

protected: // --- PROTECTED TYPES ---
  typedef typename Criteria::Quality Quality;

  /** \name typedefs for private members types */

  typedef _BadTriangleQueue<FaceHandle, Quality> BadTriangles;

protected:
  // --- PROTECTED MEMBER DATA ---

  Criteria& criteria; /**<The meshing criteria */
  Previous& previous;

  /** List of bad finite faces */
  BadTriangles badTriangles;

  _TriangleBadness currentBadness;

public:
  /** \name CONSTRUCTORS */

  _BadTrianglesLevelBase(Tr& t, Criteria& initialCriteria, Previous& prev)
    : TriangulationTraits(t), criteria(initialCriteria), previous(prev)
  {
  }

  /** \Name MESHER_LEVEL FUNCTIONS */

  /** Scans all faces in domain and put them in the map if they are
      bad. It is the primitive scan_triangulation of section [RINE2007].3.1,
      and lines 7 to 9 of figure [SHEW2002].38. With respect to that figure,
      the skinny triangles whose small angle separates two input segments
      are not excluded: it is the decision of the Terminator that drops them. */
  void scanTriangulationImpl()
  {
    badTriangles.clear();

    for(typename Tr::FiniteFacesIterator fit =
          triangulationRefImpl().finiteFacesBegin();
        fit != triangulationRefImpl().finiteFacesEnd();
        ++fit)
    {
      if( fit->isInDomain() )
        {
          Quality q;
          _TriangleBadness badness = isBad(fit, q);
          if( badness != GOOD )
            pushInBadTriangles(fit, q);
        }
    }
  }

  /**
   * Triangles that the circumcenter p of the face will remove, with the Bowyer-Watson algorithm for
   * constrained triangulations (section [SHEW2002].3.1). The search of p begins at the face, as
   * proposed in section [RUPP1995].6. When there are not encroached edges, p is always inside of
   * the triangulation (lemma 1 of section [SHEW2002].3.1).
   */
  Zone conflictsZoneImpl(const Point& p, FaceHandle fh)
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

  /** Tells if the queue of bad triangles is empty or not. */
  bool isToBeRefinedEmptyImpl() const
  {
    return badTriangles.empty();
  }

  /** Get the next bad triangle. */
  FaceHandle getNextElementImpl()
  {
    FaceHandle fh = badTriangles.front();
    currentBadness = isBad(badTriangles.frontQuality());

    return fh;
  }

  /** Pop the first face of the map. */
  void popNextElementImpl()
  {
    badTriangles.popFront();
  }

  /** Returns the circumcenter of the face, as in the subroutine SplitTri of section
      [RUPP1995].2. */
  Point refinementPointImpl(const FaceHandle& f) const
  {
    auto p = triangulationRefImpl().circumcenter(f);

    return p;
  }

  /** Says to the level of the edges whether the face is too large, that is
      condition B of section [SHEW2002].6.3.
      \todo ?? */
  void beforeConflictsImpl(const FaceHandle&, const Point&)
  { /// @todo modularize
    previous.setTriangleOversized(currentBadness ==
                                       OVERSIZED);
  }

  /** Remove the conflicting faces from the bad faces map. */
  void beforeInsertionImpl(const FaceHandle&, const Point&,
                           Zone& zone)
  {
    /** @todo Perhaps this function is useless. */
    for(long i = 0; i < zone.faces.size(); ++i)
      {
        const FaceHandle fh = zone.faces.get(i);
        if(fh->isInDomain() )
          removeBadTriangle(fh);
        if(zone.locateType != Tr::VERTEX) {
          fh->setInDomain(false);
        }
      }
  }

  /** Second part of the Bowyer-Watson insertion: joins the boundary of the hole with p. */
  VertexHandle insertImpl(const Point& p, Zone& zone)
  {
    if( zone.locateType == Tr::VERTEX )
      return zone.locatedFace->vertex(zone.locatedIndex);
    auto v = triangulationRefImpl().
      starHole(p, zone.boundaryEdges, zone.faces);
    return v;
  }

  /** Restore markers in the star of `v`. It is the primitive after_insertion of section
      [RINE2007].3.1. */
  void afterInsertionImpl(const VertexHandle& v)
  {
    typename Tr::FaceCirculator fc =
      triangulationRefImpl().incidentFaces(v), fcbegin(fc);
    do {
      fc->setInDomain(true);
    } while (++fc != fcbegin);
    computeNewBadTriangles(v);
  }

private:
  /** \name AUXILIARY FUNCTIONS */

  /** Auxiliary function called to put a new face in the map. */
  void pushInBadTriangles(FaceHandle fh, const Quality& q);

public:
  /** \name Functions that maintain the map of bad faces. */

  /**
   * Updates the map with faces incident to the vertex \a v. It is public because the visitor of the
   * edges calls it.
   */
  void computeNewBadTriangles(VertexHandle v);

  // In the case of locateType == VERTEX
  void computeNewBadTriangles(const typename Zone::Faces& faces);

  /** Auxiliary function called to erase a face handle from the map. */
  void removeBadTriangle(FaceHandle fh);

public:
  /** \name ACCESS FUNCTION */

  _TriangleBadness isBad(const FaceHandle fh, Quality& q) const;
  _TriangleBadness isBad(Quality q) const;
}; // end class _BadTrianglesLevelBase

// --- PRIVATE MEMBER FUNCTIONS ---

template <typename Tr, typename Criteria, typename Previous>
inline
void _BadTrianglesLevelBase<Tr, Criteria, Previous>::
pushInBadTriangles(FaceHandle fh, const Quality& q)
{
  badTriangles.insert(fh, q);
}

template <typename Tr, typename Criteria, typename Previous>
inline
void _BadTrianglesLevelBase<Tr, Criteria, Previous>::
removeBadTriangle(FaceHandle fh)
{
  badTriangles.erase(fh);
}

/**
 * Tests the new triangles, that are the ones incident to the new vertex: lines 50, 54 and 55 of the
 * subroutine NewVertex in figure [SHEW2002].39. With respect to the article, current implementation
 * adds an extra check: the triangles that are as small as the rounding errors are accepted.
 */
template <typename Tr, typename Criteria, typename Previous>
void _BadTrianglesLevelBase<Tr, Criteria, Previous>::
computeNewBadTriangles(VertexHandle v)
{
  typename Tr::FaceCirculator fc = triangulationRefImpl().incidentFaces(v), fcbegin(fc);
  do {
    if(!triangulationRefImpl().isInfinite(fc))
      if( fc->isInDomain() )
        {
          Quality q;
          _TriangleBadness badness = isBad(fc, q);
          if( badness != GOOD ) {
            _PlanarBox box(fc->vertex(0)->point());
            box.include(fc->vertex(1)->point());
            box.include(fc->vertex(2)->point());
            if(box.isWithin(4)) {
              continue;
            }
            pushInBadTriangles(fc, q);
          }
        }
  } while(++fc!=fcbegin);
}

template <typename Tr, typename Criteria, typename Previous>
void _BadTrianglesLevelBase<Tr, Criteria, Previous>::
computeNewBadTriangles(const typename Zone::Faces& faces)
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

template <typename Tr, typename Criteria, typename Previous>
inline
_TriangleBadness
_BadTrianglesLevelBase<Tr, Criteria, Previous>::
isBad(const FaceHandle f, Quality& q) const
{
  return criteria.isBadObject()(f, q);
}

template <typename Tr, typename Criteria, typename Previous>
inline
_TriangleBadness
_BadTrianglesLevelBase<Tr, Criteria, Previous>::
isBad(Quality q) const
{
  return criteria.isBadObject()(q);
}

/** The mesher level of the faces, whose previous level is the one of the edges. */
template <typename Tr, typename Self, typename Previous>
struct _BadTrianglesLevelTypes
{
  typedef _MesherLevel <
    Tr,
    Self,
    typename Tr::FaceHandle,
    Previous,
    _TriangulationMesherLevelTraits2<Tr>
    >
  FacesMesherLevel;
}; // end _BadTrianglesLevelTypes

template <typename Tr,
          typename Criteria,
          typename Previous,
          typename Base = _BadTrianglesLevelBase<Tr, Criteria, Previous> >
class _BadTrianglesLevel :
  public Base,
  public _BadTrianglesLevelTypes<Tr,
    _BadTrianglesLevel<Tr, Criteria, Previous, Base>,
    Previous>::FacesMesherLevel
{
public:
  typedef _BadTrianglesLevel<Tr, Criteria, Previous, Base> Self;
  typedef typename _BadTrianglesLevelTypes<Tr, Self, Previous>
    ::FacesMesherLevel Mesher;

public:
  _BadTrianglesLevel(Tr& t, Criteria& criteria, Previous& previous)
    : Base(t, criteria, previous), Mesher(previous)
  {
  }
}; // end _BadTrianglesLevel

#endif // CGAL_BAD_TRIANGLES_LEVEL_H
