// Copyright (c) 2004-2005  INRIA Sophia-Antipolis (France).
// All rights reserved.
//
// This file is part of CGAL (www.cgal.org)
//
// $URL$
// $Id$
// SPDX-License-Identifier: LGPL-3.0-or-later OR LicenseRef-Commercial
//
//
// Author(s)     : Laurent RINEAU

// References:
// [RINE2007] Rineau, L. and Yvinec, M. "A generic software design for Delaunay
//     refinement meshing". Computational Geometry 38(1-2), 2007, pp. 100-110.
// [RUPP1995] Ruppert, J. "A Delaunay Refinement Algorithm for Quality
//     2-Dimensional Mesh Generation". Journal of Algorithms 18(3), 1995,
//     pp. 548-585.

#ifndef CGAL_MESHER_LEVEL_H
#define CGAL_MESHER_LEVEL_H

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/common/VSDKFatalException.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector2Dd.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/mesherLevel/_MesherLevelVisitors.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/mesherLevel/_RefinementPointStatus.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/mesherLevel/_TriangulationMesherLevelTraits2.h"

/**
 * Trivial level, without elements to be refined, that is the previous one of the level with the
 * highest priority: Null_mesher_level from section [RINE2007].3.2.
 */
class _NullMesherLevel {
public:
  virtual ~_NullMesherLevel() {}

  virtual void refine(const _NullMeshVisitor&) {}

  virtual _RefinementPointStatus
  checkRefinementPoint(const Vector2Dd&,
                       _TriangulationMesherZone2&)
  {
    return PERMITTED;
  }

  virtual BOOLEAN areListsEmpty()
  {
    return TRUE;
  }
}; // end _NullMesherLevel

/**
 * Generic mesher level, as described in section [RINE2007].3.1. A Delaunay refinement is a set of
 * rules with an order of priority, and each level is responsible for one rule and for one type of
 * elements. It has the set to_be_refined of the elements that do not satisfy the rule. The levels
 * are stacked: each one knows the previous one, that has a higher priority (section
 * [RINE2007].3.2).
 *
 * It is the class Mesher_level_base whose pseudo-code is in appendix [RINE2007].A. Its methods have
 * the names of the pseudo-code, and are in two groups:
 * - Frame methods, that are common for all the levels: `refine`, `processOneElement`,
 *   `areListsEmpty` and `checkRefinementPointByAllLevels`.
 * - Primitive methods, that each level implements in a subclass, with the suffix `Impl`:
 *   `scanTriangulation`, `isToBeRefinedEmpty`, `getNextElement`, `popNextElement`,
 *   `refinementPoint` and `afterInsertion`. The method check_refinement_point of the article is
 *   divided in `checkRefinementPoint`, for the points of the levels with less priority, and
 *   `checkOwnRefinementPoint`, for its own ones.
 *
 * With respect to the article, the primitive methods are virtual. They are not resolved with the
 * curiously recurring template pattern.
 *
 * With respect to the article, the zone of conflicts of a point (`conflictsZone`), that is the set
 * of the triangles that it would remove, is found before testing it, and is shared by all the
 * steps.
 */
template <class Element, class Geometry>
class _MesherLevel : public _NullMesherLevel
{
public:
  /** Type of triangulation that is meshed. */
  typedef _ConstrainedMesh Triangulation;
  /** Type of point that are inserted into the triangulation. */
  typedef Vector2Dd Point;
  /** Type of vertex handles that are returns by insertions into the
      triangulation. */
  typedef _DelaunayMeshVertexBase2* VertexHandle;
  /** Type of the conflict zone for a point that can be inserted. */
  typedef _TriangulationMesherZone2 Zone;

private:
  /** \name Private member data */

  _NullMesherLevel& previousLevel; /**< The previous level of the refinement
                                    process. */
public:

  /** \name CONSTRUCTORS */
  _MesherLevel(_NullMesherLevel& previous)
    : previousLevel(previous)
  {
  }

  virtual ~_MesherLevel() {}

  /** \name PRIMITIVE METHODS, IMPLEMENTED IN THE SUBCLASSES */

  virtual Triangulation& triangulationRefImpl() = 0;
  /// ARENA (return): vertex of the `_CompactContainer` of the triangulation; valid until it is
  /// erased.
  virtual VertexHandle insertImpl(const Point& p, Zone& zone) = 0;
  virtual Zone conflictsZoneImpl(const Point& p, const Element& e) = 0;
  virtual void scanTriangulationImpl() = 0;
  virtual BOOLEAN isToBeRefinedEmptyImpl() = 0;
  virtual Element getNextElementImpl() = 0;
  virtual void popNextElementImpl() = 0;
  virtual Point refinementPointImpl(const Element& e) = 0;
  virtual void beforeConflictsImpl(const Element& e, const Point& p) = 0;
  virtual _RefinementPointStatus checkOwnRefinementPointImpl(const Point& p,
                                                             Zone& zone) = 0;
  virtual void beforeInsertionImpl(const Element& e, const Point& p, Zone& zone) = 0;
  /// ARENA: `vRef`: vertex of the `_CompactContainer` of the triangulation; valid until it is
  /// erased.
  virtual void afterInsertionImpl(const VertexHandle& vRef) = 0;
  virtual void afterNoInsertionImpl(const Element& e, const Point& p, Zone& zone) = 0;

  /**
   * C++ port note: it is only called by the next level, so the last one does not implement it. In
   * cpp it is not instantiated.
   */
  virtual _RefinementPointStatus checkRefinementPointImpl(const Point&, Zone&)
  {
    return PERMITTED;
  }

  /** \name FUNCTIONS IMPLEMENTED IN THE SUBCLASSES */

  /**  Access to the triangulation */
  Triangulation& triangulation()
  {
    return triangulationRefImpl();
  }

  /// ARENA (return): vertex of the `_CompactContainer` of the triangulation; valid until it is
  /// erased.
  VertexHandle insert(const Point& p, Zone& z)
  {
    return insertImpl(p, z);
  }

  Zone conflictsZone(const Point& p, const Element& e)
  {
    return conflictsZoneImpl(p, e);
  }

  /** Called before the first refinement, to initialized the queue of
      elements that should be refined. */
  void scanTriangulation()
  {
    scanTriangulationImpl();
  }

  /** Tells if, as regards the elements of type \c Element, the refinement is
      done. */
  BOOLEAN isToBeRefinedEmpty()
  {
    return isToBeRefinedEmptyImpl();
  }

  /** Retrieves the next element that could be refined. */
  Element getNextElement()
  {
    return getNextElementImpl();
  }

  /** Remove from the list the next element that could be refined. */
  void popNextElement()
  {
    popNextElementImpl();
  }

  /** Gives the point that should be inserted to refine the element \c e */
  Point refinementPoint(const Element& e)
  {
    return refinementPointImpl(e);
  }

  /** Actions before testing conflicts for point \c p and element \c e */
  void beforeConflicts(const Element& e, const Point& p,
                       const _NullMeshVisitor& visitor)
  {
    _MeshVisitorCopy copy(visitor);
    copy.get().beforeConflicts(e, p);
    beforeConflictsImpl(e, p);
  }

  /** Tells if, as regards this level of the refinement process, if the
      point conflicts with something, and do what is needed. The return
      type is made of two booleans:
        - the first one tells if the point can be inserted,
        - in case of, the first one is \c false, the second one tells if
        the tested element should be reconsidered latter.
  */
  _RefinementPointStatus checkOwnRefinementPoint(const Point& p,
                                                 Zone& zone)
  {
    return checkOwnRefinementPointImpl(p, zone);
  }

  /** Tells if, as regards this level of the refinement process, the
      point can be inserted, and does what is needed. If it can not, the result
      also tells if the tested element should be reconsidered later.
      This function is called by the superior level, if any.
      From section [RINE2007].3.1, "if p has been computed by a lower priority level and encroaches
      some constrained element e handled by this level, p is rejected and e is added in the
      to_be_refined set".
  */
  virtual _RefinementPointStatus
  checkRefinementPoint(const Point& p,
                       Zone& zone)
  {
    return checkRefinementPointImpl(p, zone);
  }

  /**
   * Actions before inserting the point \c p in order to refine the
   * element \c e. The zone of conflicts is \c zone.
   */
  void beforeInsertion(const Element& e, const Point& p, Zone& zone,
                       const _NullMeshVisitor& visitor)
  {
    _MeshVisitorCopy copy(visitor);
    copy.get().beforeInsertion(e, p, zone);
    beforeInsertionImpl(e, p, zone);
  }

  /** Actions after having inserted the point.
   *  \param vh is the vertex handle of the inserted point,
   *  \param visitor is the visitor.
   */
  /// ARENA: `vhRef`: vertex of the `_CompactContainer` of the triangulation; valid until it is
  /// erased.
  void afterInsertion(VertexHandle vhRef, const _NullMeshVisitor& visitor)
  {
    _MeshVisitorCopy copy(visitor);
    afterInsertionImpl(vhRef);
    copy.get().afterInsertion(vhRef);
  }

  /** Actions after testing conflicts for point \c p and element \c e
   *  if no point is inserted. */
  void afterNoInsertion(const Element& e, const Point& p, Zone& zone,
                        const _NullMeshVisitor& visitor)
  {
    _MeshVisitorCopy copy(visitor);
    afterNoInsertionImpl(e, p, zone);
    copy.get().afterNoInsertion(e, p, zone);
  }

  /** \name MESHING PROCESS
   *
   * The following functions use the functions that are implemented in the
   * derived classes.
   *
   */

  /**
   * Tells it the algorithm is done, regarding elements of type \c Element
   * or elements of previous levels.
   */
  virtual BOOLEAN areListsEmpty()
  {
    return ( previousLevel.areListsEmpty() &&
             isToBeRefinedEmpty() );
  }

  /** Refines elements of this level and previous levels.
   *
   *  It follows the method refine of appendix [RINE2007].A: before each element of this level, the
   *  previous ones are refined until they do not have any. For the two levels of a planar mesh, it
   *  is the main loop of DelaunayRefine in section [RUPP1995].2, where the encroached segments are
   *  split before any skinny triangle.
   */
  virtual void refine(const _NullMeshVisitor& visitor)
  {
    _MeshVisitorCopy copy(visitor);
    while(! areListsEmpty() )
    {
      previousLevel.refine(copy.get().previousLevel());
      if(! isToBeRefinedEmpty() )
        processOneElement(copy.get());
    }
  }

  /**
   * This function takes one element from the queue, and try to refine
   * it. It returns \c true if one point has been inserted.
   *
   * Together with `tryToRefineElement`, it follows the method process_one_element of appendix
   * [RINE2007].A. In the article, the element is also removed from the set after a successful
   * insertion. Here it is not necessary, because it disappears from the triangulation, and the
   * primitive methods of each level discard it.
   * @todo Merge with tryToRefineElement().
   */
  BOOLEAN processOneElement(_NullMeshVisitor& visitor)
  {
    Element e = getNextElement();

    const _RefinementPointStatus result
      = tryToRefineElement(e, visitor);

    if(result == REJECTED_FOREVER)
      popNextElement();
    return result == PERMITTED;
  }

  /**
   * Finds the refinement point of an element, and inserts it if no level rejects it. With respect
   * to the article, current implementation adds an extra check: the process is stopped if the
   * element survives its own refinement point, which can only be caused by the rounding errors.
   */
  _RefinementPointStatus
  tryToRefineElement(const Element& e, _NullMeshVisitor& visitor)
  {
    Point p = refinementPoint(e);

    beforeConflicts(e, p, visitor);

    Zone zone(conflictsZone(p, e));

    const _RefinementPointStatus result = checkRefinementPointByAllLevels(p, zone);

    if(result == PERMITTED)
    {
      Geometry geom = triangulation().geometry(e);

      beforeInsertion(e, p, zone, visitor);

      /// ARENA: vertex of the `_CompactContainer` of the triangulation; valid until it is erased.
      VertexHandle vRef = insert(p, zone);

      afterInsertion(vRef, visitor);

      if(!isToBeRefinedEmpty() &&
         geom.equals(triangulation().geometry(getNextElement())) &&
         p == refinementPoint(getNextElement()))
      {
        // Stop to avoid an infinite loop
        throw VSDKFatalException(
          "_MesherLevel::tryToRefineElement(): "
          "the element is not in conflict with its refinement point!");
      }

      return PERMITTED;
    }
    else
      afterNoInsertion(e, p, zone, visitor);
    return result;
  }

  /**
   * Tells if the point can be inserted, as regards this level and the previous ones.
   *
   * It is the method check_refinement_point_by_all_levels of appendix [RINE2007].A: the levels with
   * higher priority are the first ones to accept the point.
   */
  _RefinementPointStatus
  checkRefinementPointByAllLevels(const Point& p, Zone& zone)
  {
    const _RefinementPointStatus result =
      previousLevel.checkRefinementPoint(p, zone);

    if( result != PERMITTED )
      return result;
    return checkOwnRefinementPoint(p, zone);
  }
}; // end _MesherLevel

#endif // CGAL_MESHER_LEVEL_H
