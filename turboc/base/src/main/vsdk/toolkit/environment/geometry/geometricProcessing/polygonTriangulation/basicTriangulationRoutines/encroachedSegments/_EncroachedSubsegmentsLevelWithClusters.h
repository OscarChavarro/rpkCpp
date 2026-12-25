// Copyright (c) 2004-2005  INRIA Sophia-Antipolis (France).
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
// [SHEW2000] Shewchuk, J. R. "Mesh Generation for Domains with Small Angles".
//     Proc. 16th Annual Symposium on Computational Geometry, ACM, 2000, pp. 1-10.
// [SHEW2002] Shewchuk, J. R. "Delaunay Refinement Algorithms for Triangular
//     Mesh Generation". Computational Geometry 22(1-3), 2002, pp. 21-74.
// [RUPP1995] Ruppert, J. "A Delaunay Refinement Algorithm for Quality
//     2-Dimensional Mesh Generation". Journal of Algorithms 18(3), 1995,
//     pp. 548-585.
// [RINE2007] Rineau, L. and Yvinec, M. "A generic software design for Delaunay
//     refinement meshing". Computational Geometry 38(1-2), 2007, pp. 100-110.

#ifndef CGAL_ENCROACHED_LEVEL_CLST_H
#define CGAL_ENCROACHED_LEVEL_CLST_H

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/encroachedSegments/_SubsegmentClusters.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/encroachedSegments/_EncroachedSubsegmentsLevelBase.h"

/**
 * Base of the first level of the mesher, that is the one of the encroached subsegments. It handles
 * clusters, with the help of a `_SubsegmentClusters` object.
 *
 * It is the level Edges_level_2 of section [RINE2007].4.1, that has two features for the small
 * angles of the input:
 * - The edges of the clusters are split at concentric shells, as described in section [RUPP1995].6
 *   (figure [RUPP1995].25) and section [SHEW2000].5 (figure [SHEW2000].11). See
 *   `refinementPointImpl` and `splitAtConcentricShell`.
 * - A cluster is not split when that would jeopardize the termination. It is the decision of the
 *   algorithm "Terminator" of section [SHEW2000].6. See `checkRefinementPointImpl`.
 *
 * The criterion defines which edges are encroached: it is `_DiametralCircleCriterion` or
 * `_CircleTestCriterion`.
 */
class _EncroachedSubsegmentsLevelBaseWithClusters :
    public _EncroachedSubsegmentsLevelBase
{
  typedef _DelaunayMeshVertexBase2* VertexHandle;
  typedef _DelaunayMeshFaceBase2* FaceHandle;
  typedef _HandlePair<_DelaunayMeshFaceBase2*, int> Edge;
  typedef Vector2Dd Point;

  typedef _TriangulationMesherZone2 Zone;

  typedef _SubsegmentClusters::Cluster Cluster;

  /* --- private data --- */
  _SubsegmentClusters& clusters;

  BOOLEAN startVertexHasACluster, endVertexHasACluster;
  BOOLEAN clusterSplit;
  Cluster startCluster, endCluster;
  long startClusterIndex, endClusterIndex;

public:

  /** \name CONSTRUCTORS */

  _EncroachedSubsegmentsLevelBaseWithClusters(_ConstrainedMesh& tr,
                                              _SubsegmentClusters& allClusters,
                                              const _EncroachmentCriterion& criterion,
                                              _NullMesherLevel& previous);

  /** \name FUNCTIONS NEEDED BY _MesherLevel OVERRIDDEN BY THIS CLASS. */

  /**
   * Point where an edge is split. It is the primitive `refinementPoint` of section [RINE2007].3.1,
   * with the rule of section [SHEW2000].5: when one end of the edge is the apex of a cluster, the
   * point is on one of the shells around it.
   *
   * When both ends are, the article chooses the shells of any of them. Here the edge is split at
   * its midpoint, so each half only has one cluster.
   */
  virtual Point refinementPointImpl(const Edge& edge);

  /**
   * Adds to the one of the base class the update of the clusters of the edge: the half that is
   * incident to the apex takes the place of the whole edge.
   */
  /// ARENA: `vRef`: vertex of the `_CompactContainer` of the triangulation; valid until it is
  /// erased.
  virtual void afterInsertionImpl(const VertexHandle& vRef);

  /**
   * Tests if `p` encroaches upon the edges of the boundary of its zone, and pushes the encroached
   * ones that can be split in the queue.
   *
   * `p` is the circumcenter of a bad triangle t = `z.parentFace`. If it encroaches upon some edge,
   * it is rejected, and this method decides which of the encroached edges are split instead. It is
   * the decision of the Terminator, from sections [SHEW2000].6 and [SHEW2002].6.3. In the
   * pseudo-code of figure [SHEW2002].38, the method is lines 14 to 22 (see `isSplitPermitted`).
   *
   * r_g is the insertion radius of the grandparent of the new vertex. Line 19 of the pseudo-code
   * also accepts the length of the shortest edge of t, that is simpler to find and is the one used
   * here. It is never less than r_g, so it splits fewer clusters, and it may leave more skinny
   * triangles.
   *
   * The results are the ones of section [RINE2007].4.1. With REJECTED, t stays in the queue for
   * another try, as in line 24 of the pseudo-code. With REJECTED_FOREVER, t remains in the mesh. The
   * article only drops it when no edge is split. Here the last encroached edge decides, so t may
   * also be dropped when another one is split.
   *
   * With this decision the refinement always ends (theorem 3 of section [SHEW2000].6, and theorem
   * 11 of section [SHEW2002].6.3), and the angles that remain have a lower bound that depends on
   * the smallest one of the input (theorem 4 of section [SHEW2000].6).
   */
  virtual _RefinementPointStatus
  checkRefinementPointImpl(const Point& p,
                           Zone& z);

private:
  /** \name Auxiliary functions to handle clusters. */

  /**
   * Whether an encroached edge is split. It is the subroutine SplitPermitted of figure
   * [SHEW2002].38, lines 27 to 35, together with the test of the size of line 21. `cluster` is the
   * one of the edge, when there is only one.
   *
   * The edge is split if one of these is true, with the names of section [SHEW2002].6.3:
   * - Condition D: it does not belong to any cluster, or it has one at each end.
   * - Condition B: the triangle is too large.
   * - Conditions C and E: the edges of its cluster do not have the same length.
   * - Condition A: r_min >= r_g, so the division does not create an edge shorter than the existing
   *   ones. Both are compared squared, and r_min is only known when the others are false.
   *
   * Condition F, that depends on the ancestors of the vertex, is optional in both articles, and it
   * is not used.
   */
  BOOLEAN isSplitPermitted(BOOLEAN v1HasACluster, BOOLEAN v2HasACluster,
                        const Cluster& cluster, double squaredRg) const;

  /// ARENA: `fRef`: face of the `_CompactContainer` of the triangulation; valid until it is erased.
  double shortestEdgeSquaredLength(FaceHandle fRef);

  /**
   * Point of the edge `vaRef` `vbRef` that is on one of the concentric circular shells around the apex
   * `vaRef`. From section [RUPP1995].6, the radius of each shell doubles the one of the previous
   * shell, and the edge is split at the one that is the nearest to its midpoint (figure
   * [RUPP1995].25).
   *
   * `innerShellPoint` and `outerShellPoint` are on two consecutive shells, at each side of the
   * midpoint, and `shellRadiusVector` goes from the apex to the one that is being found.
   *
   * The unit D of the radii D 2^i is a fixed constant in section [RUPP1995].6, and 1 in section
   * [SHEW2000].5. Here it is the length of the shortest edge of the cluster, so the result does not
   * depend on the unit of the coordinates. All the edges of the cluster get the same lengths, which
   * is what the method needs. Once the cluster is reduced, its edges are split in half.
   */
  /// ARENA: `vaRef`, `vbRef`: vertex of the `_CompactContainer` of the triangulation; valid until
  /// it is erased.
  Point splitAtConcentricShell(VertexHandle vaRef, VertexHandle vbRef, const Cluster& c) const;
}; // end class _EncroachedSubsegmentsLevelBaseWithClusters

/**
 * The mesher level of the edges. It is the one with the highest priority, so its previous level is
 * the null one (section [RINE2007].3.2).
 */
class _EncroachedSubsegmentsLevelWithClusters :
  public _EncroachedSubsegmentsLevelBaseWithClusters
{
public:
  _EncroachedSubsegmentsLevelWithClusters(_ConstrainedMesh& t,
                                          _SubsegmentClusters& c,
                                          const _EncroachmentCriterion& criterion,
                                          _NullMesherLevel& nullLevel)
    : _EncroachedSubsegmentsLevelBaseWithClusters(t, c, criterion, nullLevel)
  {
  }
}; // end class _EncroachedSubsegmentsLevelWithClusters

#endif // CGAL_ENCROACHED_LEVEL_CLST_H
