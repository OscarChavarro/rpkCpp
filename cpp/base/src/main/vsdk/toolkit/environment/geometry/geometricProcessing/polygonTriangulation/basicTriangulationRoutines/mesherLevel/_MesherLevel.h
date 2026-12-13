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

#include "vsdk/toolkit/common/VSDKFatalException.h"

/**
 * Result of testing a refinement point. The first three have the names of section [RINE2007].4.1.
 * The others are used by the three-dimensional meshers of CGAL.
 */
enum _RefinementPointStatus {
  PERMITTED = 0
  , REJECTED
  , REJECTED_FOREVER
  , THE_FACET_TO_REFINE_IS_NOT_IN_ITS_CONFLICT_ZONE
  , ELEMENT_WAS_A_ZOMBIE
  , COULD_NOT_LOCK_ZONE
  , COULD_NOT_LOCK_ELEMENT
};

/**
 * Trivial level, without elements to be refined, that is the previous one of the level with the
 * highest priority: Null_mesher_level from section [RINE2007].3.2.
 */
struct _NullMesherLevel {
  template <typename Visitor>
  void refine(Visitor) {}

  template <typename P, typename Z>
  _RefinementPointStatus checkRefinementPoint(P, Z)
  {
    return PERMITTED;
  }

  bool areListsEmpty() const
  {
    return true;
  }
}; // end _NullMesherLevel

/**
 * Generic mesher level, as described in section [RINE2007].3.1. A Delaunay refinement is a set of
 * rules with an order of priority, and each level is responsible for one rule and for one type of
 * elements. It has the set to_be_refined of the elements that do not satisfy the rule. The levels
 * are stacked: each one knows the previous one, that has a higher priority (section
 * [RINE2007].3.2).
 *
 * It is the class Mesher_level_base whose pseudo-code is in appendix [RINE2007].A, with the same
 * template parameters. Its methods have the names of the pseudo-code, and are in two groups:
 * - Frame methods, that are common for all the levels: `refine`, `processOneElement`,
 *   `areListsEmpty` and `checkRefinementPointByAllLevels`.
 * - Primitive methods, that each level implements in `Derived`, with the suffix `Impl`:
 *   `scanTriangulation`, `isToBeRefinedEmpty`, `getNextElement`, `popNextElement`,
 *   `refinementPoint` and `afterInsertion`. The method check_refinement_point of the article is
 *   divided in `checkRefinementPoint`, for the points of the levels with less priority, and
 *   `checkOwnRefinementPoint`, for its own ones.
 *
 * As in the article, the primitive methods are not virtual: they are resolved with the curiously
 * recurring template pattern (see `derived`).
 *
 * With respect to the article, the zone of conflicts of a point (`conflictsZone`), that is the set
 * of the triangles that it would remove, is found before testing it, and is shared by all the
 * steps.
 */
template <
  class Tr, /**< The triangulation type. */
  class Derived, /**< Derived class, that implements methods. */
  class Element, /**< Type of elements that this level refines. */
  class Previous, /* = _NullMesherLevel, */
  /**< Previous level type, defaults to
     \c _NullMesherLevel. */
  class TriangulationTraits /** Traits class that defines types for the
         triangulation. */
  >
class _MesherLevel
{
public:
  /** Type of triangulation that is meshed. */
  typedef Tr Triangulation;
  /** Type of point that are inserted into the triangulation. */
  typedef typename Triangulation::Point Point;
  /** Type of vertex handles that are returns by insertions into the
      triangulation. */
  typedef typename Triangulation::VertexHandle VertexHandle;
  /** Type of the conflict zone for a point that can be inserted. */
  typedef typename TriangulationTraits::Zone Zone;

  typedef Previous PreviousLevel;

private:
  /** \name Private member functions */

  /** Curiously recurring template pattern. */
  Derived& derived()
  {
    return static_cast<Derived&>(*this);
  }

  //@}

  /** \name Private member data */

  Previous& previousLevel; /**< The previous level of the refinement
                                    process. */
public:

  /** \name CONSTRUCTORS */
  _MesherLevel(PreviousLevel& previous)
    : previousLevel(previous)
  {
  }

  /** \name FUNCTIONS IMPLEMENTED IN THE CLASS \c Derived */

  /**  Access to the triangulation */
  Triangulation& triangulation()
  {
    return derived().triangulationRefImpl();
  }

  VertexHandle insert(Point p, Zone& z)
  {
    return derived().insertImpl(p, z);
  }

  Zone conflictsZone(const Point& p, Element e)
  {
    return derived().conflictsZoneImpl(p, e);
  }

  /** Called before the first refinement, to initialized the queue of
      elements that should be refined. */
  void scanTriangulation()
  {
    derived().scanTriangulationImpl();
  }

  /** Tells if, as regards the elements of type \c Element, the refinement is
      done. */
  bool isToBeRefinedEmpty()
  {
    return derived().isToBeRefinedEmptyImpl();
  }

  /** Retrieves the next element that could be refined. */
  Element getNextElement()
  {
    return derived().getNextElementImpl();
  }

  /** Remove from the list the next element that could be refined. */
  void popNextElement()
  {
    derived().popNextElementImpl();
  }

  /** Gives the point that should be inserted to refine the element \c e */
  Point refinementPoint(const Element& e)
  {
    return derived().refinementPointImpl(e);
  }

  /** Actions before testing conflicts for point \c p and element \c e */
  template <typename MeshVisitor>
  void beforeConflicts(const Element& e, const Point& p,
                       MeshVisitor visitor)
  {
    visitor.beforeConflicts(e, p);
    derived().beforeConflictsImpl(e, p);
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
    return derived().checkOwnRefinementPointImpl(p, zone);
  }

  /** Tells if, as regards this level of the refinement process, the
      point can be inserted, and does what is needed. If it can not, the result
      also tells if the tested element should be reconsidered later.
      This function is called by the superior level, if any.
      From section [RINE2007].3.1, "if p has been computed by a lower priority level and encroaches
      some constrained element e handled by this level, p is rejected and e is added in the
      to_be_refined set".
  */
  _RefinementPointStatus
  checkRefinementPoint(const Point& p,
                       Zone& zone)
  {
    return derived().checkRefinementPointImpl(p, zone);
  }

  /**
   * Actions before inserting the point \c p in order to refine the
   * element \c e. The zone of conflicts is \c zone.
   */
  template <class MeshVisitor>
  void beforeInsertion(Element& e, const Point& p, Zone& zone,
                       MeshVisitor visitor)
  {
    visitor.beforeInsertion(e, p, zone);
    derived().beforeInsertionImpl(e, p, zone);
  }

  /** Actions after having inserted the point.
   *  \param vh is the vertex handle of the inserted point,
   *  \param visitor is the visitor.
   */
  template <class MeshVisitor>
  void afterInsertion(VertexHandle vh, MeshVisitor visitor)
  {
    derived().afterInsertionImpl(vh);
    visitor.afterInsertion(vh);
  }

  /** Actions after testing conflicts for point \c p and element \c e
   *  if no point is inserted. */
  template <class MeshVisitor>
  void afterNoInsertion(const Element& e, const Point& p, Zone& zone,
                        MeshVisitor visitor)
  {
    derived().afterNoInsertionImpl(e, p, zone);
    visitor.afterNoInsertion(e, p, zone);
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
  bool areListsEmpty()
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
  template <class MeshVisitor>
  void refine(MeshVisitor visitor)
  {
    while(! areListsEmpty() )
    {
      previousLevel.refine(visitor.previousLevel());
      if(! isToBeRefinedEmpty() )
        processOneElement(visitor);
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
  template <class MeshVisitor>
  bool processOneElement(MeshVisitor& visitor)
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
  template <class MeshVisitor>
  _RefinementPointStatus
  tryToRefineElement(Element e, MeshVisitor& visitor)
  {
    Point p = refinementPoint(e);

    beforeConflicts(e, p, visitor);

    Zone zone = conflictsZone(p, e);

    // Rounding can put a constructed point outside the circumcircles of both
    // faces of the edge being refined. In that case there is no hole to star.
    // Restore any state changed before the search and report the failure.
    if(zone.locateType != Triangulation::VERTEX && zone.boundaryEdges.size() < 3) {
      afterNoInsertion(e, p, zone, visitor);
      throw VSDKFatalException(
        "_MesherLevel::tryToRefineElement(): invalid conflict zone for refinement point");
    }

    const _RefinementPointStatus result = checkRefinementPointByAllLevels(p, zone);

    if(result == PERMITTED)
    {
      auto geom = triangulation().geometry(e);

      beforeInsertion(e, p, zone, visitor);

      VertexHandle v = insert(p, zone);

      afterInsertion(v, visitor);

      if(false == isToBeRefinedEmpty() &&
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

#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/mesherLevel/_MesherLevelVisitors.h"

#endif // CGAL_MESHER_LEVEL_H
