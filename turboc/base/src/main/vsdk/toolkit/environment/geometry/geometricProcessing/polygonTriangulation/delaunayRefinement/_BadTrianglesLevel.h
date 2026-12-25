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

#include "vsdk/toolkit/common/linealAlgebra/Vector2Dd.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/encroachedSegments/_EncroachedSubsegmentsLevelWithClusters.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/mesherLevel/_MesherLevel.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/mesherLevel/_MesherLevelDefaultImplementations.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/mesherLevel/_TriangulationMesherLevelTraits2.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/planar/_PlanarTriangle.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/delaunayRefinement/_BadTriangleQueue.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/delaunayRefinement/_DelaunayMeshSizeCriteria2.h"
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
class _BadTrianglesLevelBase :
    public _MesherLevel<_DelaunayMeshFaceBase2*, _PlanarTriangle>,
    public _TriangulationMesherLevelTraits2,
    public _NoOwnRefinementPointCheck,
    public _NoAfterNoInsertion
{
public:
  typedef _DelaunayMeshVertexBase2*        VertexHandle;
  typedef _DelaunayMeshFaceBase2*          FaceHandle;

  typedef Vector2Dd                        Point;

  typedef _TriangulationMesherLevelTraits2 TriangulationTraits;
  typedef _TriangulationMesherZone2 Zone;

protected: // --- PROTECTED TYPES ---
  typedef _MesherLevel<_DelaunayMeshFaceBase2*, _PlanarTriangle> Mesher;
  typedef _DelaunayMeshSizeCriteria2 Criteria;
  typedef _EncroachedSubsegmentsLevelWithClusters Previous;
  typedef _DelaunayMeshSizeCriteria2::Quality Quality;

  /** \name typedefs for private members types */

  typedef _BadTriangleQueue BadTriangles;

protected:
  // --- PROTECTED MEMBER DATA ---

  Criteria& criteria; /**<The meshing criteria */
  Previous& previous;

  /** List of bad finite faces */
  BadTriangles badTriangles;

  _TriangleBadness currentBadness;

public:
  /** \name CONSTRUCTORS */

  _BadTrianglesLevelBase(_ConstrainedMesh& t, Criteria& initialCriteria, Previous& prev);

  /** \Name MESHER_LEVEL FUNCTIONS */

  /** Scans all faces in domain and put them in the map if they are
      bad. It is the primitive scan_triangulation of section [RINE2007].3.1,
      and lines 7 to 9 of figure [SHEW2002].38. With respect to that figure,
      the skinny triangles whose small angle separates two input segments
      are not excluded: it is the decision of the Terminator that drops them. */
  virtual void scanTriangulationImpl();

  /**
   * Triangles that the circumcenter p of the face will remove, with the Bowyer-Watson algorithm for
   * constrained triangulations (section [SHEW2002].3.1). The search of p begins at the face, as
   * proposed in section [RUPP1995].6. When there are not encroached edges, p is always inside of
   * the triangulation (lemma 1 of section [SHEW2002].3.1).
   */
  /// ARENA: `fhRef`: face of the `_CompactContainer` of the triangulation; valid until it is
  /// erased.
  virtual Zone conflictsZoneImpl(const Point& p, const FaceHandle& fhRef);

  // C++ port note: in cpp the primitives of the mesher level that are in the other base classes do
  // not have to be repeated.

  virtual _ConstrainedMesh& triangulationRefImpl()
  {
    return TriangulationTraits::triangulationRefImpl();
  }

  virtual _RefinementPointStatus checkOwnRefinementPointImpl(const Point& p, Zone& zone)
  {
    return _NoOwnRefinementPointCheck::checkOwnRefinementPointImpl(p, zone);
  }

  /// ARENA: `fhRef`: face of the `_CompactContainer` of the triangulation; valid until it is
  /// erased.
  virtual void afterNoInsertionImpl(const FaceHandle& fhRef, const Point& p, Zone& zone)
  {
    _NoAfterNoInsertion::afterNoInsertionImpl(fhRef, p, zone);
  }

  /** Tells if the queue of bad triangles is empty or not. */
  virtual BOOLEAN isToBeRefinedEmptyImpl()
  {
    return badTriangles.empty();
  }

  /** Get the next bad triangle. */
  /// ARENA (return): face of the `_CompactContainer` of the triangulation; valid until it is
  /// erased.
  virtual FaceHandle getNextElementImpl();

  /** Pop the first face of the map. */
  virtual void popNextElementImpl()
  {
    badTriangles.popFront();
  }

  /** Returns the circumcenter of the face, as in the subroutine SplitTri of section
      [RUPP1995].2. */
  /// ARENA: `fRef`: face of the `_CompactContainer` of the triangulation; valid until it is erased.
  virtual Point refinementPointImpl(const FaceHandle& fRef)
  {
    Point p = triangulationRefImpl().circumcenter(fRef);

    return p;
  }

  /** Says to the level of the edges whether the face is too large, that is
      condition B of section [SHEW2002].6.3.
      \todo ?? */
  virtual void beforeConflictsImpl(const FaceHandle&, const Point&)
  { /// @todo modularize
    previous.setTriangleOversized(currentBadness ==
                                       OVERSIZED);
  }

  /** Remove the conflicting faces from the bad faces map. */
  virtual void beforeInsertionImpl(const FaceHandle&, const Point&,
                                   Zone& zone);

  /** Second part of the Bowyer-Watson insertion: joins the boundary of the hole with p. */
  /// ARENA (return): vertex of the `_CompactContainer` of the triangulation; valid until it is
  /// erased.
  virtual VertexHandle insertImpl(const Point& p, Zone& zone);

  /** Restore markers in the star of `vRef`. It is the primitive after_insertion of section
      [RINE2007].3.1. */
  /// ARENA: `vRef`: vertex of the `_CompactContainer` of the triangulation; valid until it is
  /// erased.
  virtual void afterInsertionImpl(const VertexHandle& vRef);

private:
  /** \name AUXILIARY FUNCTIONS */

  /** Auxiliary function called to put a new face in the map. */
  /// ARENA: `fhRef`: face of the `_CompactContainer` of the triangulation; valid until it is
  /// erased.
  void pushInBadTriangles(FaceHandle fhRef, const Quality& q);

public:
  /** \name Functions that maintain the map of bad faces. */

  /**
   * Updates the map with faces incident to the vertex \a v. It is public because the visitor of the
   * edges calls it.
   */
  /// ARENA: `vRef`: vertex of the `_CompactContainer` of the triangulation; valid until it is
  /// erased.
  void computeNewBadTriangles(VertexHandle vRef);

  // In the case of locateType == VERTEX
  void computeNewBadTriangles(const Zone::Faces& faces);

  /** Auxiliary function called to erase a face handle from the map. */
  /// ARENA: `fhRef`: face of the `_CompactContainer` of the triangulation; valid until it is
  /// erased.
  void removeBadTriangle(FaceHandle fhRef);

public:
  /** \name ACCESS FUNCTION */

  /// ARENA: `fhRef`: face of the `_CompactContainer` of the triangulation; valid until it is
  /// erased.
  _TriangleBadness isBad(const FaceHandle fhRef, Quality& q) const;
  _TriangleBadness isBad(Quality q) const;
}; // end class _BadTrianglesLevelBase

/** The mesher level of the faces, whose previous level is the one of the edges. */
class _BadTrianglesLevel :
  public _BadTrianglesLevelBase
{
public:
  _BadTrianglesLevel(_ConstrainedMesh& t,
                     _DelaunayMeshSizeCriteria2& initialCriteria,
                     _EncroachedSubsegmentsLevelWithClusters& prev)
    : _BadTrianglesLevelBase(t, initialCriteria, prev)
  {
  }
}; // end _BadTrianglesLevel

#endif // CGAL_BAD_TRIANGLES_LEVEL_H
