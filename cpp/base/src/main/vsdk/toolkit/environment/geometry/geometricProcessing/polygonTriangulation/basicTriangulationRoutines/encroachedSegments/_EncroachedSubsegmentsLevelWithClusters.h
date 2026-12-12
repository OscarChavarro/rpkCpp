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

#ifndef CGAL_ENCROACHED_SUBSEGMENTS_LEVEL_WITH_CLUSTERS_H
#define CGAL_ENCROACHED_SUBSEGMENTS_LEVEL_WITH_CLUSTERS_H

#include "java/lang/Math.h"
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
 * \param Tr is the type of triangulation on which the level acts.
 * \param EncroachmentCriterion defines which edges are encroached:
 *        `_DiametralCircleCriterion`, that is the default one, or
 *        `_CircleTestCriterion`.
 * \param Container is the type of container. It defaults to a filtered
 *        queue of `VertexHandle` pair (see `_FilteredQueueContainer`).
 */
template <
  class Tr,
  class EncroachmentCriterion = _DiametralCircleCriterion<Tr>,
  class Container =
    typename _EncroachedSubsegmentsLevelBaseTypes<Tr>::DefaultContainer
>
class _EncroachedSubsegmentsLevelBaseWithClusters :
    public _EncroachedSubsegmentsLevelBase<Tr, EncroachmentCriterion, Container>
{
  typedef _EncroachedSubsegmentsLevelBase<Tr, EncroachmentCriterion, Container> Super;

  typedef typename Tr::VertexHandle VertexHandle;
  typedef typename Tr::FaceHandle FaceHandle;
  typedef typename Tr::Edge Edge;
  typedef typename Tr::Point Point;

  typedef typename _TriangulationMesherLevelTraits2<Tr>::Zone Zone;

  typedef typename _SubsegmentClusters<Tr>::Cluster Cluster;

  /* --- private data --- */
  _SubsegmentClusters<Tr>& clusters;

  bool startVertexHasACluster, endVertexHasACluster;
  mutable bool clusterSplit;
  Cluster startCluster, endCluster;
  long startClusterIndex, endClusterIndex;

public:

  /** \name CONSTRUCTORS */

  _EncroachedSubsegmentsLevelBaseWithClusters(Tr& tr, _SubsegmentClusters<Tr>& allClusters)
    : Super(tr), clusters(allClusters)
  {
  }

  /** \name FUNCTIONS NEEDED BY _MesherLevel OVERRIDDEN BY THIS CLASS. */

  /**
   * Point where an edge is split. It is the primitive `refinementPoint` of section [RINE2007].3.1,
   * with the rule of section [SHEW2000].5: when one end of the edge is the apex of a cluster, the
   * point is on one of the shells around it.
   *
   * When both ends are, the article chooses the shells of any of them. Here the edge is split at
   * its midpoint, so each half only has one cluster.
   */
  Point refinementPointImpl(const Edge& edge)
  {
    this->startVertex = edge.first->vertex(Tr::cw (edge.second));
    this->endVertex = edge.first->vertex(Tr::ccw(edge.second));

    startVertexHasACluster = false;
    endVertexHasACluster = false;
    clusterSplit = false;

    // true below to remove startCluster and endCluster because they will
    // be restored by updateCluster(...).
    if( clusters.getCluster(this->startVertex,this->endVertex,startCluster,startClusterIndex) ) {
      if( clusters.getCluster(this->endVertex,this->startVertex,endCluster,endClusterIndex) )
        { // both ends are clusters
          startVertexHasACluster = true;
          endVertexHasACluster = true;
          return this->maybeSnapToExistingVertex(edge,
              _PlanarConstructions::midpoint(this->startVertex->point(), this->endVertex->point()));
      } else {
        // startVertex only is a cluster
        startVertexHasACluster = true;
        return this->maybeSnapToExistingVertex(edge,
            splitAtConcentricShell(this->startVertex, this->endVertex, startCluster));
      }
    } else
    if( clusters.getCluster(this->endVertex,this->startVertex,endCluster,endClusterIndex) ){
      // endVertex only is a cluster
      endVertexHasACluster = true;
      return this->maybeSnapToExistingVertex(edge,
          splitAtConcentricShell(this->endVertex, this->startVertex, endCluster));
    } else {
      // no cluster

      return Super::refinementPointImpl(edge);
    }
  };

  /**
   * Adds to the one of the base class the update of the clusters of the edge: the half that is
   * incident to the apex takes the place of the whole edge.
   */
  void afterInsertionImpl(const VertexHandle& v)
  {
    Super::afterInsertionImpl(v);
    if( startVertexHasACluster )
      clusters.updateCluster(startCluster,startClusterIndex,
                             this->startVertex,this->endVertex,v,clusterSplit);
    if( endVertexHasACluster )
      clusters.updateCluster(endCluster,endClusterIndex,
                             this->endVertex,this->startVertex,v,clusterSplit);
  }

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
  _RefinementPointStatus
  checkRefinementPointImpl(const Point& p,
                           Zone& z)
  {
    _RefinementPointStatus status = PERMITTED;

    // r_g^2. p is the circumcenter of zone.parentFace.
    const double& squaredRg = shortestEdgeSquaredLength(z.parentFace);

    for(long k = 0; k < z.boundaryEdges.size(); ++k)
      {
        const FaceHandle& fh = z.boundaryEdges.get(k).first;
        const int& i = z.boundaryEdges.get(k).second;

        if(fh->isConstrained(i) &&
           this->encroachmentCriterion.isEncroached(this->constrainedTriangulation, fh, i, p))
          {
            const VertexHandle& v1 = fh->vertex( this->constrainedTriangulation.cw (i));
            const VertexHandle& v2 = fh->vertex( this->constrainedTriangulation.ccw(i));

            status = REJECTED;

            bool v1HasACluster = clusters.getCluster(v1,v2,startCluster,startClusterIndex);
            bool v2HasACluster = clusters.getCluster(v2,v1,endCluster,endClusterIndex);

            if( isSplitPermitted(v1HasACluster, v2HasACluster,
                                 v2HasACluster ? endCluster : startCluster, squaredRg) )
              this->addEncroachedSubsegment(v1, v2);
            else
              status = REJECTED_FOREVER;
          }
      }

    return status;
  }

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
  bool isSplitPermitted(bool v1HasACluster, bool v2HasACluster,
                        const Cluster& cluster, double squaredRg) const
  {
    const bool conditionD = v1HasACluster == v2HasACluster;
    if( conditionD )
      return true;

    const bool conditionB = this->isTriangleOversized;
    const bool conditionsCOrE = !cluster.isReduced();
    if( conditionB || conditionsCOrE )
      return true;

    const bool conditionA = cluster.squaredRmin >= squaredRg;
    return conditionA;
  }

  double shortestEdgeSquaredLength(FaceHandle f)
  {
    const Point& pa = (f->vertex(0))->point();
    const Point& pb = (f->vertex(1))->point();
    const Point& pc = (f->vertex(2))->point();

    double a, b, c;
    a = _PlanarConstructions::squaredDistance(pb, pc);
    b = _PlanarConstructions::squaredDistance(pc, pa);
    c = _PlanarConstructions::squaredDistance(pa, pb);

    const double smallest = c < b ? c : b;
    return smallest < a ? smallest : a;
  }

  /**
   * Point of the edge `va` `vb` that is on one of the concentric circular shells around the apex
   * `va`. From section [RUPP1995].6, the radius of each shell doubles the one of the previous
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
  Point splitAtConcentricShell(VertexHandle va, VertexHandle vb, const Cluster& c) const
  {
    clusterSplit = true;

    const Point& a = va->point();
    const Point& b = vb->point();

    if( c.isReduced() ) {
      return _PlanarConstructions::midpoint(a, b);
    }
    else
      {
        const Point midpoint = _PlanarConstructions::midpoint(a, b);

        Vector2Dd shellRadiusVector = midpoint.subtract(a).multiply(
            java::Math::sqrt(c.minimumSquaredLength /
                             _PlanarConstructions::squaredDistance(a, b)));

        Point innerShellPoint = a.add(shellRadiusVector), outerShellPoint(innerShellPoint);

        do {
          innerShellPoint = a.add(shellRadiusVector);
          shellRadiusVector = shellRadiusVector.multiply(2);
          outerShellPoint = a.add(shellRadiusVector);
        } while(_PlanarConstructions::squaredDistance(a, outerShellPoint) <=
                _PlanarConstructions::squaredDistance(a, midpoint));

        // The shell that is the closest one to the midpoint is the best one for splitting
        if( _PlanarConstructions::squaredDistance(innerShellPoint, midpoint) >
            _PlanarConstructions::squaredDistance(midpoint, outerShellPoint) )
          return outerShellPoint;
        return innerShellPoint;
      }
  }
}; // end class _EncroachedSubsegmentsLevelBaseWithClusters

template <
  typename Tr,
  typename EncroachmentCriterion = _DiametralCircleCriterion<Tr>,
  typename Base = _EncroachedSubsegmentsLevelBaseWithClusters<Tr,
                                                  EncroachmentCriterion>
>
struct _EncroachedSubsegmentsLevelWithClusters :
  public Base,
  public _EncroachedSubsegmentsLevelTypes<Tr,
    _EncroachedSubsegmentsLevelWithClusters<Tr, EncroachmentCriterion, Base>
    >::EdgesMesherLevel
{
  typedef _EncroachedSubsegmentsLevelWithClusters<Tr, EncroachmentCriterion, Base> Self;
  typedef typename _EncroachedSubsegmentsLevelTypes<Tr,
                                               Self>::EdgesMesherLevel
                                 Mesher;
public:
  _EncroachedSubsegmentsLevelWithClusters(Tr& t,
                                          _SubsegmentClusters<Tr>& c,
                                          _NullMesherLevel& nullLevel)
    : Base(t, c), Mesher(nullLevel)
  {
  }
}; // end _EncroachedSubsegmentsLevelWithClusters

#endif // CGAL_ENCROACHED_SUBSEGMENTS_LEVEL_WITH_CLUSTERS_H
