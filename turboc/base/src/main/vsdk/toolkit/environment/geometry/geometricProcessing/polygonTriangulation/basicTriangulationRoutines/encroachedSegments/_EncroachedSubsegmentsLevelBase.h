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

#ifndef CGAL_ENCROACHED_LEVEL_BASE_H
#define CGAL_ENCROACHED_LEVEL_BASE_H

#include <stddef.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector2Dd.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/planar/_PlanarSegment.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/mesherLevel/_MesherLevelDefaultImplementations.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/mesherLevel/_FilteredQueueContainer.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/mesherLevel/_MesherLevel.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/mesherLevel/_TriangulationMesherLevelTraits2.h"

/** Object predicate that tests if a given edge, as its two vertices, is
    really an edge of the triangulation and is constrained.
    It is the condition "if s is still an edge of T" of the subroutine
    SplitEncroachedSubsegments, line 38 of figure [SHEW2002].39.
*/
class _IsAConstrainedEdge {
  typedef _HandlePair<_DelaunayMeshVertexBase2*,
                      _DelaunayMeshVertexBase2*> ConstrainedEdge;

  /// BORROW: mesh of the caller; must outlive this predicate; never deleted here.
  const _ConstrainedMesh* triangulationRef;
  /// ARENA: face of the `_CompactContainer` of the triangulation; valid until it is erased.
  _DelaunayMeshFaceBase2* faceRef;
  int edgeIndex;
public:
  /** \param tr is the triangulation. */
  explicit _IsAConstrainedEdge(const _ConstrainedMesh& tr)
    : triangulationRef(&tr), faceRef(NULL), edgeIndex(-1) {}

  BOOLEAN operator()(const ConstrainedEdge& ce)
  {
    return triangulationRef->isEdge(ce.getFirst(), ce.getSecond(), faceRef,edgeIndex) &&
      faceRef->isConstrained(edgeIndex);
  }

  _HandlePair<_DelaunayMeshFaceBase2*, int>
  result() const
  {
    return _HandlePair<_DelaunayMeshFaceBase2*, int>(faceRef, edgeIndex);
  }
};

/**
 * What says whether an edge is encroached. It is `_DiametralCircleCriterion` or
 * `_CircleTestCriterion`.
 *
 * C++ port note: in cpp the criterion is a parameter of the templates of the levels.
 */
class _EncroachmentCriterion
{
public:
  typedef _DelaunayMeshVertexBase2* VertexHandle;
  typedef _DelaunayMeshFaceBase2* FaceHandle;
  typedef Vector2Dd Point;

  virtual ~_EncroachmentCriterion() {}

  /** Whether the edge (`fhRef`, `i`) is encroached by the vertices that are opposite to it. */
  /// ARENA: `fhRef`: face of the `_CompactContainer` of the triangulation; valid until it is
  /// erased.
  virtual BOOLEAN isEncroached(const _ConstrainedMesh& tr,
                               const FaceHandle& fhRef,
                               const int i) const = 0;

  /** The same test for the edge (`vaRef`, `vbRef`). */
  /// ARENA: `vaRef`, `vbRef`: vertex of the `_CompactContainer` of the triangulation; valid until
  /// it is erased.
  virtual BOOLEAN isEncroached(const _ConstrainedMesh& tr,
                               const VertexHandle& vaRef,
                               const VertexHandle& vbRef) const = 0;

  /**
   * Tests if the point `p` encroaches upon the edge (`fhRef`, `i`). It is only necessary when there is
   * a level for the faces.
   */
  /// ARENA: `fhRef`: face of the `_CompactContainer` of the triangulation; valid until it is
  /// erased.
  virtual BOOLEAN isEncroached(const _ConstrainedMesh& tr,
                               const FaceHandle& fhRef,
                               const int i,
                               const Point& p) const;
};

/**
 * Criterion that says whether an edge is encroached, by the vertices of its two triangles or by a
 * given point. The edges that are not encroached are strictly locally conforming Gabriel.
 *
 * From section [RUPP1995].2, a vertex encroaches upon a segment if it is inside of its diametral
 * circle, the one that has the segment as its diameter. It is the case when the segment is seen
 * from the vertex with an obtuse angle. The points on the circle do not encroach upon the segment,
 * as opposed to the implementation described in appendix [SHEW2002].A.
 *
 * It is enough to test the vertices of the two triangles of the edge. It is the second local
 * criterion of section [RUPP1995].6, "it is present, but opposite an obtuse angle in a Delaunay
 * triangle", and figure [SHEW2002].41 explains why it is also valid in a constrained triangulation.
 */
class _DiametralCircleCriterion : public _EncroachmentCriterion
{
public:
  /** Whether the edge (`fhRef`, `i`) is encroached by the vertices that are opposite to it. */
  /// ARENA: `fhRef`: face of the `_CompactContainer` of the triangulation; valid until it is
  /// erased.
  virtual BOOLEAN isEncroached(const _ConstrainedMesh& tr,
                               const FaceHandle& fhRef,
                               const int i) const;

  /** The same test for the edge (`vaRef`, `vbRef`). */
  /// ARENA: `vaRef`, `vbRef`: vertex of the `_CompactContainer` of the triangulation; valid until
  /// it is erased.
  virtual BOOLEAN isEncroached(const _ConstrainedMesh& tr,
                               const VertexHandle& vaRef,
                               const VertexHandle& vbRef) const;

  /**
   * Tests if the point `p` encroaches upon the edge (`fhRef`, `i`).
   */
  /// ARENA: `fhRef`: face of the `_CompactContainer` of the triangulation; valid until it is
  /// erased.
  virtual BOOLEAN isEncroached(const _ConstrainedMesh& tr,
                               const FaceHandle& fhRef,
                               const int i,
                               const Point& p) const;

  /**
   * Tests if the point `p` encroaches upon the edge (`vaRef`, `vbRef`): it sees the edge with an obtuse
   * angle.
   */
  /// ARENA: `vaRef`, `vbRef`: vertex of the `_CompactContainer` of the triangulation; valid until
  /// it is erased.
  virtual BOOLEAN isEncroached(const _ConstrainedMesh&,
                               const VertexHandle& vaRef,
                               const VertexHandle& vbRef,
                               const Point& p) const;
};

/**
 * Base of the first level of the mesher, that is the one of the encroached subsegments. It does not
 * handle clusters.
 *
 * It is the rule that splits the encroached segments, "while any segment s is encroached upon,
 * SplitSeg(s)", of the algorithm DelaunayRefine in section [RUPP1995].2. As the level Edges_level
 * of section [RINE2007].3.2, it has the primitive methods of section [RINE2007].3.1 (see
 * `_MesherLevel`). It is also the subroutine SplitEncroachedSubsegments of figure [SHEW2002].39,
 * with the diametral circles, and the container is its queue of encroached subsegments.
 *
 * The criterion defines which edges are encroached: it is `_DiametralCircleCriterion` or
 * `_CircleTestCriterion`. The container is a filtered queue of `VertexHandle` pairs (see
 * `_FilteredQueueContainer`).
 */
class _EncroachedSubsegmentsLevelBase :
    public _MesherLevel<_HandlePair<_DelaunayMeshFaceBase2*, int>, _PlanarSegment>,
    public _FilteredQueueContainer<
      _HandlePair<_DelaunayMeshVertexBase2*, _DelaunayMeshVertexBase2*>,
      _IsAConstrainedEdge,
      _HandlePair<_DelaunayMeshFaceBase2*, int> >,
    public _NoOwnRefinementPointCheck
{
public:
  typedef _Triangulation2::FiniteEdgesIterator FiniteEdgesIterator;
  typedef _TriangulationDsFaceCirculator2 FaceCirculator;

  typedef _DelaunayMeshVertexBase2* VertexHandle;
  typedef _DelaunayMeshFaceBase2* FaceHandle;
  typedef _HandlePair<_DelaunayMeshFaceBase2*, int> Edge;
  typedef Vector2Dd Point;

  typedef _TriangulationMesherZone2 Zone;

  typedef _HandlePair<_DelaunayMeshVertexBase2*,
                      _DelaunayMeshVertexBase2*> ConstrainedEdge;

private:
  typedef _MesherLevel<_HandlePair<_DelaunayMeshFaceBase2*, int>,
                       _PlanarSegment> Mesher;
  typedef _FilteredQueueContainer<
    _HandlePair<_DelaunayMeshVertexBase2*, _DelaunayMeshVertexBase2*>,
    _IsAConstrainedEdge,
    _HandlePair<_DelaunayMeshFaceBase2*, int> > Container;

public:
  /**
   * Edge that is being split, and whether the faces at each side of it are in the domain.
   * `_EncroachedSubsegmentsLevelVisitor` stores it here, because the visitors are copied.
   */
  class SplitSubsegment {
  private:
    /// ARENA: `startVertexRef`, `endVertexRef`: vertex of the `_CompactContainer` of the
    /// triangulation; valid until it is erased.
    VertexHandle startVertexRef, endVertexRef;
    BOOLEAN leftInDomain, rightInDomain;

  public:
    SplitSubsegment() : startVertexRef(NULL), endVertexRef(NULL), leftInDomain(FALSE), rightInDomain(FALSE) {}

    /// ARENA (return): vertex of the `_CompactContainer` of the triangulation; valid until it is
    /// erased.
    const VertexHandle &getStartVertex() const { return startVertexRef; }
    /// ARENA: `valueRef`: vertex of the `_CompactContainer` of the triangulation; valid until it is
    /// erased.
    void setStartVertex(const VertexHandle &valueRef) { startVertexRef = valueRef; }
    /// ARENA (return): vertex of the `_CompactContainer` of the triangulation; valid until it is
    /// erased.
    const VertexHandle &getEndVertex() const { return endVertexRef; }
    /// ARENA: `valueRef`: vertex of the `_CompactContainer` of the triangulation; valid until it is
    /// erased.
    void setEndVertex(const VertexHandle &valueRef) { endVertexRef = valueRef; }
    BOOLEAN isLeftInDomain() const { return leftInDomain; }
    void setLeftInDomain(BOOLEAN value) { leftInDomain = value; }
    BOOLEAN isRightInDomain() const { return rightInDomain; }
    void setRightInDomain(BOOLEAN value) { rightInDomain = value; }
  };

  const SplitSubsegment& getSplitSubsegment() const { return splitSubsegment; }
  void setSplitSubsegment(const SplitSubsegment& subsegment) { splitSubsegment = subsegment; }

protected:
  /* --- protected data --- */

  _ConstrainedMesh& constrainedTriangulation; /**< The triangulation itself. */

  /** Predicates to filter edges. */
  const _IsAConstrainedEdge isAConstrainedEdge;

  /** Says which edges are encroached. */
  const _EncroachmentCriterion& encroachmentCriterion;

  /// ARENA: `startVertexRef`, `endVertexRef`: vertex of the `_CompactContainer` of the
  /// triangulation; valid until it is erased.
  VertexHandle startVertexRef, endVertexRef;

  BOOLEAN isTriangleOversized;

  SplitSubsegment splitSubsegment;
  //@}

  /** Lines 3 to 5 of figure [SHEW2002].38: the edges that are encroached at the beginning. */
  void scanSubsegments();

  public:
  /** \name CONSTRUCTORS */

  _EncroachedSubsegmentsLevelBase(_ConstrainedMesh& tr,
                                  const _EncroachmentCriterion& criterion,
                                  _NullMesherLevel& previous);

  /** \name HELPING FUNCTIONS */

  // void clear() // implemented in the Container base class

  /**
   * Whether the face that is being refined is too large: condition B of section [SHEW2002].6.3.
   */
  void setTriangleOversized(BOOLEAN b);

  /** \name Functions that this level must declare. */

  virtual _ConstrainedMesh& triangulationRefImpl()
  {
    return constrainedTriangulation;
  }

  /// ARENA: `fhRef`: face of the `_CompactContainer` of the triangulation; valid until it is
  /// erased.
  BOOLEAN isFlippable(FaceHandle fhRef, int i) const
  {
    BOOLEAN result = constrainedTriangulation.isFlippable(fhRef, i);
    return result;
  }

  /**
   * Triangles that the new vertex p of an edge will remove. It is the first part of the
   * Bowyer-Watson insertion in a constrained triangulation (section [SHEW2002].3.1), that begins at
   * the two faces of the edge, so p does not have to be searched in the whole triangulation
   * (section [RUPP1995].6).
   *
   * The branch for a point that is already a vertex, after `maybeSnapToExistingVertex`, is not
   * in the articles. The flips that restore the Delaunay property are done to find the triangles
   * that change, and then they are undone. `insertImpl` repeats them.
   */
  virtual Zone conflictsZoneImpl(const Point& p, const Edge& edge);

  /** Second part of the Bowyer-Watson insertion: joins the boundary of the hole with p. */
  /// ARENA (return): vertex of the `_CompactContainer` of the triangulation; valid until it is
  /// erased.
  virtual VertexHandle insertImpl(const Point& p, Zone& zone);

  /** Scans all constrained edges and put them in the queue if they are
      encroached. It is the primitive scan_triangulation of section
      [RINE2007].3.1. */
  virtual void scanTriangulationImpl()
  {
    clear();
    scanSubsegments();
  } // end scanTriangulationImpl()

  // C++ port note: in cpp the primitives of the mesher level that are in the other base classes do
  // not have to be repeated.

  /** Tells if the queue of encroached subsegments is empty or not. */
  virtual BOOLEAN isToBeRefinedEmptyImpl() { return Container::isToBeRefinedEmptyImpl(); }

  /** Get the next encroached subsegment. */
  virtual Edge getNextElementImpl() { return Container::getNextElementImpl(); }

  /** Pop the first edge of the queue. */
  virtual void popNextElementImpl() { Container::popNextElementImpl(); }

  virtual _RefinementPointStatus checkOwnRefinementPointImpl(const Point& p, Zone& zone)
  {
    return _NoOwnRefinementPointCheck::checkOwnRefinementPointImpl(p, zone);
  }

  /** This version computes the refinement point without handling
      clusters. The refinement point of an edge is just the middle point of
      the segment, as in the subroutine SplitSeg of section [RUPP1995].2.
      Saves the handles of the edge that will be split.
      This function is overridden in `_EncroachedSubsegmentsLevelBaseWithClusters`.
  */
  virtual Point refinementPointImpl(const Edge& edge);

  // Vertex that encroaches an edge and its squared distance to it.
  class EncroachingVertex {
  private:
    /// ARENA: vertex of the `_CompactContainer` of the triangulation; valid until it is erased.
    VertexHandle vertexRef;
    double squaredDistance;

  public:
    /// ARENA: `vRef`: vertex of the `_CompactContainer` of the triangulation; valid until it is
    /// erased.
    EncroachingVertex(VertexHandle vRef, double d) : vertexRef(vRef), squaredDistance(d) {}

    /// ARENA (return): vertex of the `_CompactContainer` of the triangulation; valid until it is
    /// erased.
    const VertexHandle &getVertex() const { return vertexRef; }
    /// ARENA: `valueRef`: vertex of the `_CompactContainer` of the triangulation; valid until it is
    /// erased.
    void setVertex(const VertexHandle &valueRef) { vertexRef = valueRef; }
    double getSquaredDistance() const { return squaredDistance; }
    void setSquaredDistance(double value) { squaredDistance = value; }
  };

  // The vertex is null if the edge is not encroached by its neighbors.
  EncroachingVertex getClosestEncroachingVertex(Edge e) const;

  /**
   * Replaces the refinement point by the vertex that encroaches upon the edge, when that vertex is
   * on the edge except for the rounding errors. It avoids new vertices that are almost at the
   * position of another one. It is not in the articles, that have exact coordinates.
   */
  Point maybeSnapToExistingVertex(const Edge& edge, Point p) const;

  /** Unmark as constrained. */
  virtual void beforeConflictsImpl(const Edge& e, const Point&)
  {
    setConstraintAtBothSides(e, FALSE);
  }

  /** Remark as constrained. */
  virtual void afterNoInsertionImpl(const Edge& e, const Point&, Zone&)
  {
    setConstraintAtBothSides(e, TRUE);
  }

  /** Does nothing. */
  virtual void beforeInsertionImpl(const Edge&, const Point&, Zone&)
  {
  }

  /**
   * Scans the edges of the star boundary, and pushes the encroached ones in the queue.
   *
   * It is the primitive after_insertion of section [RINE2007].3.1. The edges that may be encroached
   * by the new vertex v are the ones opposite to it in its triangles (lines 50 to 53 of the
   * subroutine NewVertex in figure [SHEW2002].39). The two halves of the split edge are also tested
   * (lines 46 to 49 of the same figure). It is a local update, as proposed in section [RUPP1995].6.
   */
  /// ARENA: `vRef`: vertex of the `_CompactContainer` of the triangulation; valid until it is
  /// erased.
  virtual void afterInsertionImpl(const VertexHandle& vRef);

protected:
  /** \name Auxiliary functions */

  void setConstraintAtBothSides(const Edge& e, BOOLEAN isConstrained)
  {
    const Edge mirror = triangulationRefImpl().mirrorEdge(e);
    e.getFirst()->setConstraint(e.getSecond(), isConstrained);
    mirror.getFirst()->setConstraint(mirror.getSecond(), isConstrained);
  }

  /** Add an edge `e` in the queue. */
  void addEncroachedSubsegment(const Edge& e)
  {
    /// ARENA: vertex of the `_CompactContainer` of the triangulation; valid until it is erased.
    const VertexHandle vaRef = e.getFirst()->vertex(constrainedTriangulation. cw(e.getSecond()));
    /// ARENA: vertex of the `_CompactContainer` of the triangulation; valid until it is erased.
    const VertexHandle vbRef = e.getFirst()->vertex(constrainedTriangulation.ccw(e.getSecond()));
    addBadElement(ConstrainedEdge(vaRef, vbRef)); // see the Container
  }

  /** Add an edge `(va, vb)` in the queue. */
  /// ARENA: `vaRef`, `vbRef`: vertex of the `_CompactContainer` of the triangulation; valid until
  /// it is erased.
  void addEncroachedSubsegment(const VertexHandle& vaRef,
                               const VertexHandle& vbRef)
  {
    addBadElement(ConstrainedEdge(vaRef, vbRef)); // see the Container
  }

}; // end class _EncroachedSubsegmentsLevelBase

#endif // CGAL_ENCROACHED_LEVEL_BASE_H
