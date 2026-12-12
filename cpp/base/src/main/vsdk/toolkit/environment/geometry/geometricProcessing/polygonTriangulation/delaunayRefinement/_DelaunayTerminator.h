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
// [SHEW2000] Shewchuk, J. R. "Mesh Generation for Domains with Small Angles".
//     Proc. 16th Annual Symposium on Computational Geometry, ACM, 2000, pp. 1-10.
// [SHEW2002] Shewchuk, J. R. "Delaunay Refinement Algorithms for Triangular
//     Mesh Generation". Computational Geometry 22(1-3), 2002, pp. 21-74.
// [RINE2007] Rineau, L. and Yvinec, M. "A generic software design for Delaunay
//     refinement meshing". Computational Geometry 38(1-2), 2007, pp. 100-110.

#ifndef CGAL_DELAUNAY_TERMINATOR_H
#define CGAL_DELAUNAY_TERMINATOR_H

#include "java/util/ArrayDeque.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/encroachedSegments/_EncroachedSubsegmentsLevelWithClusters.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/delaunayRefinement/_DelaunayMeshSizeCriteria2.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/delaunayRefinement/_EncroachedSubsegmentsLevelVisitor.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/delaunayRefinement/_BadTrianglesLevel.h"

/**
 * Delaunay refinement of a constrained triangulation: the algorithm DelaunayRefine of section
 * [RUPP1995].2, with the modifications of sections [SHEW2000].3 and [SHEW2000].6, that are the ones
 * of the algorithm "Terminator". From section [SHEW2000].3, it has two rules:
 * - An encroached subsegment is split. It has priority over the other rule.
 * - A skinny triangle is split at its circumcenter, or else the subsegments upon which the point
 *   encroaches are split.
 *
 * The implementation is the one of section [RINE2007].4.1: each rule is a mesher level,
 * `subsegmentsLevel` and `trianglesLevel`, and `visitor` links them.
 *
 * Correspondence with the pseudo-code of figures [SHEW2002].38 and [SHEW2002].39:
 * - line 1, the constrained Delaunay triangulation: it is received. [RUPP1995] begins with the
 *   Delaunay one instead.
 * - line 2, the triangles outside of the domain are removed: they are only marked as not being in
 *   the domain, and they are never split.
 * - lines 3 to 5: `_EncroachedSubsegmentsLevelBase::scanSubsegments`.
 * - lines 7 to 9: `_BadTrianglesLevelBase::scanTriangulationImpl`. They are done before line 6, and
 *   the visitor then updates the set.
 * - lines 6, 10 to 13, 15 to 17, and 25: `_MesherLevel::refine`,
 *   `_MesherLevel::processOneElement` and `_MesherLevel::tryToRefineElement`.
 * - lines 14, 18 to 24, and SplitPermitted, lines 27 to 35:
 *   `_EncroachedSubsegmentsLevelBaseWithClusters::checkRefinementPointImpl` and
 *   `isSplitPermitted`, in the same class.
 * - SplitEncroachedSubsegments, lines 36 to 49: the level of the edges, with the shells of
 *   `_EncroachedSubsegmentsLevelBaseWithClusters::refinementPointImpl`. Lines 40 to 43 are for the
 *   diametral lenses, that are not used.
 * - NewVertex, lines 50 to 55: `_EncroachedSubsegmentsLevelBase::afterInsertionImpl` and
 *   `_BadTrianglesLevelBase::computeNewBadTriangles`.
 * - not in the articles: `markFacets` and the other marking functions.
 */
template <typename Tr, typename Crit>
class _DelaunayTerminator
{
  typedef typename Tr::FaceHandle FaceHandle;

  typedef typename Tr::Point Point;

  /** \name Types needed for private member data */
  typedef _EncroachedSubsegmentsLevelWithClusters<Tr,
    _DiametralCircleCriterion<Tr> > SubsegmentsLevel;

  typedef _BadTrianglesLevel<Tr, Crit, SubsegmentsLevel> TrianglesLevel;

public:

  typedef Crit Criteria;

  /** \name Types needed to mark the domain for DelaunayMesh2<Tr> */

  typedef java::ArrayList<Point> Seeds;

private:
  // --- PRIVATE MEMBER DATA ---
  Tr& triangulation;
  Criteria criteria;
  _NullMesherLevel nullLevel;
  _NullMeshVisitor nullVisitor;
  _SubsegmentClusters<Tr> clusters;
  SubsegmentsLevel subsegmentsLevel;
  TrianglesLevel trianglesLevel;
  _BadTrianglesLevelVisitor<TrianglesLevel> visitor;

public:
  /** \name CONSTRUCTORS */
  _DelaunayTerminator(Tr& triangulation, const Criteria& initialCriteria = Criteria())
    : triangulation(triangulation),
      criteria(initialCriteria),
      nullLevel(),
      nullVisitor(),
      clusters(triangulation),
      subsegmentsLevel(triangulation, clusters, nullLevel),
      trianglesLevel(triangulation, criteria, subsegmentsLevel),
      visitor(trianglesLevel, subsegmentsLevel, nullVisitor)
  {
  }

public:
  /** \name MARKING FUNCTIONS */

  /** Procedure that marks facets according to a list of seeds. */
  static void markFacets(Tr& tr,
                         const Seeds& seeds,
                         bool mark = false)
  {
    if (tr.dimension()<2) return;
    if( !seeds.isEmpty() )
      {
        for(typename Tr::AllFacesIterator it=tr.allFacesBegin();
            it!=tr.allFacesEnd();
            ++it)
          it->setInDomain(!mark);

        for(long i = 0; i < seeds.size(); ++i)
          {
            FaceHandle fh=tr.locate(seeds.get(i));
            if(fh != FaceHandle())
              propagateMarks(fh, mark);
          }
        propagateMarks(tr.infiniteFace(), false);
      }
    else
      markConvexHull(tr);
  }

  /**
   * Marks all faces of the convex hull but those connected to the
   * infinite faces.
   */
  static void markConvexHull(Tr& tr)
  {
    for(typename Tr::AllFacesIterator fit=tr.allFacesBegin();
        fit!=tr.allFacesEnd();
        ++fit)
      fit->setInDomain(true);
    propagateMarks(tr.infiniteFace(), false);
  }

  /** Propagates the mark `mark` recursively. */
  static void propagateMarks(const FaceHandle fh, bool mark)
  {
    java::ArrayDeque<FaceHandle> faceQueue;
    fh->setInDomain(mark);
    faceQueue.addLast(fh);
    while( !faceQueue.isEmpty() )
      {
        FaceHandle fh = faceQueue.removeFirst();
        for(int i=0;i<3;i++)
          {
            const FaceHandle& nb = fh->neighbor(i);
            if( !fh->isConstrained(i) && (mark != nb->isInDomain()) )
              {
                nb->setInDomain(mark);
                faceQueue.addLast(nb);
              }
          }
      }
  }
  /** \name MESHING FUNCTIONS */

  /**
   * As in section [RINE2007].3.1, "the whole Delaunay refinement process is launched by a call to
   * the refine() method of the mesher level of lowest priority".
   */
  void refineMesh()
  {
    trianglesLevel.refine(visitor);
  }

  /** \name STEP BY STEP FUNCTIONS */

  /**
     Initialize the data structures
     (The call of this function is REQUIRED before any step by step
     operation).
  */
  void init()
  {
    propagateMarks(triangulation.infiniteFace(), false);
    clusters.createClusters();
    subsegmentsLevel.scanTriangulation();
    trianglesLevel.scanTriangulation();
  }
}; // end class _DelaunayTerminator

/** Refines the faces of `t` that are marked in the domain. */
template<typename Tr, typename Criteria>
void
refineDelaunayMesh(Tr& t, const Criteria& criteria)
{
  _DelaunayTerminator<Tr, Criteria> mesher(t, criteria);
  mesher.init();
  mesher.refineMesh();
}

#endif // CGAL_DELAUNAY_TERMINATOR_H
