// Copyright (c) 2004-2005  INRIA Sophia-Antipolis (France).
// Copyright (c) 2010       GeometryFactory Sarl (France)
// All rights reserved.
//
// This file is part of CGAL (www.cgal.org).
//
// $URL$
// $Id$
// SPDX-License-Identifier: GPL-3.0-or-later OR LicenseRef-Commercial
//
//
// Author(s)     : Laurent Rineau

// References:
// [SHEW2000] Shewchuk, J. R. "Mesh Generation for Domains with Small Angles".
//     Proc. 16th Annual Symposium on Computational Geometry, ACM, 2000, pp. 1-10.
// [SHEW2002] Shewchuk, J. R. "Delaunay Refinement Algorithms for Triangular
//     Mesh Generation". Computational Geometry 22(1-3), 2002, pp. 21-74.
// [RINE2007] Rineau, L. and Yvinec, M. "A generic software design for Delaunay
//     refinement meshing". Computational Geometry 38(1-2), 2007, pp. 100-110.

#ifndef CGAL_SUBSEGMENT_CLUSTERS_H
#define CGAL_SUBSEGMENT_CLUSTERS_H

#include <stddef.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/linealAlgebra/Vector2Dd.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/_ConstrainedMesh.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/encroachedSegments/_FilterCirculator.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/triangulationDataStructure/_HandleMap.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/triangulationDataStructure/_HandlePair.h"

/** Filter of the edges around a vertex: only the constrained ones are part of the clusters. */
class _IsEdgeConstrained {
  const _ConstrainedMesh* triangulation;
public:
  typedef _TriangulationDsEdgeCirculator2 EdgeCirculator;

  _IsEdgeConstrained(const _ConstrainedMesh& tr) : triangulation(&tr)
  {}

  BOOLEAN operator()(const EdgeCirculator& ec) const
  {
    return triangulation->isConstrained(*ec);
  }
};

/**
 * Subsegment clusters of section [SHEW2000].6: sets of constrained edges with a common end, the
 * apex, where each one is separated from some other by less than 60 degrees. An apex may have
 * several independent clusters (figure [SHEW2000].14).
 *
 * All the edges of a cluster are split to the same length, because otherwise they would encroach
 * upon each other endlessly (figure [SHEW2000].11). Then, when one of them is split in half, the
 * others follow. The clusters are the first of the two features against the small angles of the
 * input that section [RINE2007].4.1 describes.
 *
 * Only the constraints that are present before the refinement have clusters. Afterwards,
 * `updateCluster` follows their divisions.
 *
 * With respect to section [SHEW2002].6.3, that ignores the small angles that are outside of the
 * domain, here all of them are considered.
 */
class _SubsegmentClusters
{
  typedef _DelaunayMeshVertexBase2*          VertexHandle;
  typedef Vector2Dd                          Point;
  typedef _TriangulationDsEdgeCirculator2    EdgeCirculator;

  /**
   *  Special type: filtered circulator that returns only constrained
   *  edges.
   */
  typedef _FilterCirculator<_TriangulationDsEdgeCirculator2,
                            _IsEdgeConstrained>
    ConstrainedEdgeCirculator;

public:
  /** \name Clusters public types */

  /**
   * `Cluster` register information about clusters.
   * A cluster is a set of vertices v_i adjacent to one vertex
   * v_0, so that angles between segments [v_0, v_i] is less than 60
   * degrees.
   *
   * It is "reduced" when all its edges have been split to the same length. In section
   * [SHEW2000].6, that length is a power of two, common for all of the clusters. Here it depends on
   * the shortest edge of each one (see `splitAtConcentricShell` in
   * `_EncroachedSubsegmentsLevelBaseWithClusters`).
   */
  class Cluster {
  public:
    BOOLEAN reduced ; ///< Is the cluster reduced?

    /// the two vertices defining the smallest angle in the cluster.
    _HandlePair<_DelaunayMeshVertexBase2*, _DelaunayMeshVertexBase2*> smallestAngle;

    /**
     * Square of r_min from section [SHEW2000].6, that is the minimum insertion radius of the
     * vertices that would be added if all the edges of the cluster were split: the length of the
     * shortest edge that would appear between them.
     */
    double squaredRmin; // squaredRmin has no meaning if reduced=false
    double minimumSquaredLength; ///< Of the edges of the cluster.

    /** Vertex of the cluster. */
    class Member {
    public:
      VertexHandle vertex;
      BOOLEAN reduced; ///< Has the corresponding segment already been split?

      // Only used by ArrayList
      Member() : vertex(NULL), reduced(FALSE) {}
      Member(VertexHandle v, BOOLEAN b) : vertex(v), reduced(b) {}
    };
    ArrayList<_SubsegmentClusters::Cluster::Member> members;

    Cluster() : reduced(FALSE), squaredRmin(0), minimumSquaredLength(0) {}

    /** Position of `v` among the members, or -1 if it is not one of them. */
    long indexOf(const VertexHandle v) const;

    /** Adds `v` if it is not a member yet. */
    void setReduced(const VertexHandle v, const BOOLEAN b);

    BOOLEAN areAllMembersReduced() const;

    BOOLEAN isReduced() const {
      return reduced;
    }
  };
private:
  /** \name Clusters associated types */

  typedef ArrayList<_SubsegmentClusters::Cluster> ClusterList;
  typedef _HandleMap<_DelaunayMeshVertexBase2*,
                     ArrayList<_SubsegmentClusters::Cluster> > ClusterMap;

private:
  /* --- protected data --- */

  _ConstrainedMesh& triangulation; /**< The triangulation itself. */

  /**
   * Map `VertexHandle -> list of Cluster`
   * Each vertex can have several clusters.
   */
  ClusterMap clusterMap;

public:
  _SubsegmentClusters(_ConstrainedMesh& tr);

  /** For all vertices, calls createClustersOfVertex(). */
  void createClusters();

private:
  /**
   * Computes clusters of the vertex `v`, using the auxiliary function
   * constructCluster().
   */
  void createClustersOfVertex(const VertexHandle v);

  /**
   * Adds the sequence `[begin, end]` to the cluster `c` and adds it
   * to the clusters of the vertex `v`.
   */
  void constructCluster(const VertexHandle v,
                        const ConstrainedEdgeCirculator& begin,
                        const ConstrainedEdgeCirculator& end,
                        Cluster c);

public:
  /** \name Functions to manage clusters during the refinement process. */

  /**
   * Updates the cluster of `[va,vb]`, putting `vm` instead of `vb`.
   * If reduction=false, the edge [va,vm] is not set reduced.
   */
  void updateCluster(Cluster& c, long it,
                     const VertexHandle va, const VertexHandle vb,
                     const VertexHandle vm,
                     BOOLEAN reduction = TRUE);

  /**
   * Returns the cluster of `[va,vb]` in `c` and return true
   * if it is in a cluster. Returns also in `it` its position
   * among the clusters of `va`.
   */
  BOOLEAN getCluster(const VertexHandle va, const VertexHandle vb,
                  Cluster& c, long& it);

  /** \name Auxiliary functions that return a boolean. */

  /**
   * Tells if the angle <pleft, pmiddle, pright> is less than 60 degrees.
   * Uses squaredCosineOfAngleTimes4() and used by
   * createClustersOfVertex().
   */
  BOOLEAN isSmallAngle(const Point& pleft,
                    const Point& pmiddle,
                    const Point& pright) const;

private:
  /** \name Helping computing functions */

  /** Returns the squared cosine of the angle <pleft, pmiddle, pright>
      times 4. */
  double squaredCosineOfAngleTimes4(const Point& pleft,
                                    const Point& pmiddle,
                                    const Point& pright) const;

  VertexHandle target(const EdgeCirculator& ec) const
  {
    return ec->first->vertex(triangulation.ccw(ec->second));
  }
}; // end class Clusters

#endif // CGAL_SUBSEGMENT_CLUSTERS_H
