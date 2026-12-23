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

  const _ConstrainedMesh* triangulation;
  _DelaunayMeshFaceBase2* face;
  int edgeIndex;
public:
  /** \param tr is the triangulation. */
  explicit _IsAConstrainedEdge(const _ConstrainedMesh& tr)
    : triangulation(&tr), face(NULL), edgeIndex(-1) {}

  BOOLEAN operator()(const ConstrainedEdge& ce)
  {
    return triangulation->isEdge(ce.first, ce.second, face,edgeIndex) &&
      face->isConstrained(edgeIndex);
  }

  _HandlePair<_DelaunayMeshFaceBase2*, int>
  result() const
  {
    return _HandlePair<_DelaunayMeshFaceBase2*, int>(face, edgeIndex);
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

  /** Whether the edge (`fh`, `i`) is encroached by the vertices that are opposite to it. */
  virtual BOOLEAN isEncroached(const _ConstrainedMesh& tr,
                               const FaceHandle& fh,
                               const int i) const = 0;

  /** The same test for the edge (`va`, `vb`). */
  virtual BOOLEAN isEncroached(const _ConstrainedMesh& tr,
                               const VertexHandle& va,
                               const VertexHandle& vb) const = 0;

  /**
   * Tests if the point `p` encroaches upon the edge (`fh`, `i`). It is only necessary when there is
   * a level for the faces.
   */
  virtual BOOLEAN isEncroached(const _ConstrainedMesh& tr,
                               const FaceHandle& fh,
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
  /** Whether the edge (`fh`, `i`) is encroached by the vertices that are opposite to it. */
  virtual BOOLEAN isEncroached(const _ConstrainedMesh& tr,
                               const FaceHandle& fh,
                               const int i) const;

  /** The same test for the edge (`va`, `vb`). */
  virtual BOOLEAN isEncroached(const _ConstrainedMesh& tr,
                               const VertexHandle& va,
                               const VertexHandle& vb) const;

  /**
   * Tests if the point `p` encroaches upon the edge (`fh`, `i`).
   */
  virtual BOOLEAN isEncroached(const _ConstrainedMesh& tr,
                               const FaceHandle& fh,
                               const int i,
                               const Point& p) const;

  /**
   * Tests if the point `p` encroaches upon the edge (`va`, `vb`): it sees the edge with an obtuse
   * angle.
   */
  virtual BOOLEAN isEncroached(const _ConstrainedMesh&,
                               const VertexHandle& va,
                               const VertexHandle& vb,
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
  public:
    VertexHandle startVertex, endVertex;
    BOOLEAN isLeftInDomain, isRightInDomain;

    SplitSubsegment() : startVertex(NULL), endVertex(NULL), isLeftInDomain(FALSE), isRightInDomain(FALSE) {}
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

  VertexHandle startVertex, endVertex;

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

  BOOLEAN isFlippable(FaceHandle fh, int i) const
  {
    BOOLEAN result = constrainedTriangulation.isFlippable(fh, i);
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
  public:
    VertexHandle vertex;
    double squaredDistance;

    EncroachingVertex(VertexHandle v, double d) : vertex(v), squaredDistance(d) {}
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
  virtual void afterInsertionImpl(const VertexHandle& v);

protected:
  /** \name Auxiliary functions */

  void setConstraintAtBothSides(const Edge& e, BOOLEAN isConstrained)
  {
    const Edge mirror = triangulationRefImpl().mirrorEdge(e);
    e.first->setConstraint(e.second, isConstrained);
    mirror.first->setConstraint(mirror.second, isConstrained);
  }

  /** Add an edge `e` in the queue. */
  void addEncroachedSubsegment(const Edge& e)
  {
    const VertexHandle va = e.first->vertex(constrainedTriangulation. cw(e.second));
    const VertexHandle vb = e.first->vertex(constrainedTriangulation.ccw(e.second));
    addBadElement(ConstrainedEdge(va, vb)); // see the Container
  }

  /** Add an edge `(va, vb)` in the queue. */
  void addEncroachedSubsegment(const VertexHandle& va,
                               const VertexHandle& vb)
  {
    addBadElement(ConstrainedEdge(va, vb)); // see the Container
  }

}; // end class _EncroachedSubsegmentsLevelBase

#endif // CGAL_ENCROACHED_LEVEL_BASE_H
