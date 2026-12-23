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

#include "java/lang/Math.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/encroachedSegments/_EncroachedSubsegmentsLevelWithClusters.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/planar/_PlanarConstructions.h"

_EncroachedSubsegmentsLevelBaseWithClusters::
_EncroachedSubsegmentsLevelBaseWithClusters(_ConstrainedMesh& tr,
                                            _SubsegmentClusters& allClusters,
                                            const _EncroachmentCriterion& criterion,
                                            _NullMesherLevel& previous)
  : _EncroachedSubsegmentsLevelBase(tr, criterion, previous), clusters(allClusters),
    startVertexHasACluster(FALSE), endVertexHasACluster(FALSE), clusterSplit(FALSE),
    startClusterIndex(0), endClusterIndex(0)
{
}

_EncroachedSubsegmentsLevelBaseWithClusters::Point
_EncroachedSubsegmentsLevelBaseWithClusters::
refinementPointImpl(const Edge& edge)
{
  startVertex = edge.first->vertex(_TriangulationCwCcw2::cw (edge.second));
  endVertex = edge.first->vertex(_TriangulationCwCcw2::ccw(edge.second));

  startVertexHasACluster = FALSE;
  endVertexHasACluster = FALSE;
  clusterSplit = FALSE;

  // true below to remove startCluster and endCluster because they will
  // be restored by updateCluster(...).
  if( clusters.getCluster(startVertex,endVertex,startCluster,startClusterIndex) ) {
    if( clusters.getCluster(endVertex,startVertex,endCluster,endClusterIndex) )
      { // both ends are clusters
        startVertexHasACluster = TRUE;
        endVertexHasACluster = TRUE;
        return maybeSnapToExistingVertex(edge,
            _PlanarConstructions::midpoint(startVertex->point(), endVertex->point()));
    } else {
      // startVertex only is a cluster
      startVertexHasACluster = TRUE;
      return maybeSnapToExistingVertex(edge,
          splitAtConcentricShell(startVertex, endVertex, startCluster));
    }
  } else
  if( clusters.getCluster(endVertex,startVertex,endCluster,endClusterIndex) ){
    // endVertex only is a cluster
    endVertexHasACluster = TRUE;
    return maybeSnapToExistingVertex(edge,
        splitAtConcentricShell(endVertex, startVertex, endCluster));
  } else {
    // no cluster

    return _EncroachedSubsegmentsLevelBase::refinementPointImpl(edge);
  }
}

void
_EncroachedSubsegmentsLevelBaseWithClusters::
afterInsertionImpl(const VertexHandle& v)
{
  _EncroachedSubsegmentsLevelBase::afterInsertionImpl(v);
  if( startVertexHasACluster )
    clusters.updateCluster(startCluster,startClusterIndex,
                           startVertex,endVertex,v,clusterSplit);
  if( endVertexHasACluster )
    clusters.updateCluster(endCluster,endClusterIndex,
                           endVertex,startVertex,v,clusterSplit);
}

_RefinementPointStatus
_EncroachedSubsegmentsLevelBaseWithClusters::
checkRefinementPointImpl(const Point& p,
                         Zone& z)
{
  _RefinementPointStatus status = PERMITTED;

  // r_g^2. p is the circumcenter of zone.parentFace.
  const double squaredRg = shortestEdgeSquaredLength(z.parentFace);

  for(long k = 0; k < z.boundaryEdges.size(); ++k)
    {
      const FaceHandle fh = z.boundaryEdges.get(k).first;
      const int i = z.boundaryEdges.get(k).second;

      if(fh->isConstrained(i) &&
         encroachmentCriterion.isEncroached(constrainedTriangulation, fh, i, p))
        {
          const VertexHandle v1 = fh->vertex( constrainedTriangulation.cw (i));
          const VertexHandle v2 = fh->vertex( constrainedTriangulation.ccw(i));

          status = REJECTED;

          BOOLEAN v1HasACluster = clusters.getCluster(v1,v2,startCluster,startClusterIndex);
          BOOLEAN v2HasACluster = clusters.getCluster(v2,v1,endCluster,endClusterIndex);

          const Cluster* edgeCluster = v2HasACluster ? &endCluster : &startCluster;
          if( isSplitPermitted(v1HasACluster, v2HasACluster, *edgeCluster, squaredRg) )
            addEncroachedSubsegment(v1, v2);
          else
            status = REJECTED_FOREVER;
        }
    }

  return status;
}

BOOLEAN
_EncroachedSubsegmentsLevelBaseWithClusters::
isSplitPermitted(BOOLEAN v1HasACluster, BOOLEAN v2HasACluster,
              const Cluster& cluster, double squaredRg) const
{
  const BOOLEAN conditionD = v1HasACluster == v2HasACluster;
  if( conditionD )
    return TRUE;

  const BOOLEAN conditionB = isTriangleOversized;
  const BOOLEAN conditionsCOrE = !cluster.isReduced();
  if( conditionB || conditionsCOrE )
    return TRUE;

  const BOOLEAN conditionA = cluster.squaredRmin >= squaredRg;
  return conditionA;
}

double
_EncroachedSubsegmentsLevelBaseWithClusters::
shortestEdgeSquaredLength(FaceHandle f)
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

_EncroachedSubsegmentsLevelBaseWithClusters::Point
_EncroachedSubsegmentsLevelBaseWithClusters::
splitAtConcentricShell(VertexHandle va, VertexHandle vb, const Cluster& c) const
{
  ((_EncroachedSubsegmentsLevelBaseWithClusters*)this)->clusterSplit = TRUE;

  const Point& a = va->point();
  const Point& b = vb->point();

  if( c.isReduced() ) {
    return _PlanarConstructions::midpoint(a, b);
  }
  else
    {
      const Point midpoint = _PlanarConstructions::midpoint(a, b);

      Vector2Dd shellRadiusVector = midpoint.subtract(a).multiply(
          Math::sqrt(c.minimumSquaredLength /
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
