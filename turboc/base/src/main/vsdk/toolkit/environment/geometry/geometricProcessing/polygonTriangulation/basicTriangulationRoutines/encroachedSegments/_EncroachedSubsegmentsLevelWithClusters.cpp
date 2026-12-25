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
  startVertexRef = edge.getFirst()->vertex(_TriangulationCwCcw2::cw (edge.getSecond()));
  endVertexRef = edge.getFirst()->vertex(_TriangulationCwCcw2::ccw(edge.getSecond()));

  startVertexHasACluster = FALSE;
  endVertexHasACluster = FALSE;
  clusterSplit = FALSE;

  // true below to remove startCluster and endCluster because they will
  // be restored by updateCluster(...).
  if( clusters.getCluster(startVertexRef,endVertexRef,startCluster,startClusterIndex) ) {
    if( clusters.getCluster(endVertexRef,startVertexRef,endCluster,endClusterIndex) )
      { // both ends are clusters
        startVertexHasACluster = TRUE;
        endVertexHasACluster = TRUE;
        return maybeSnapToExistingVertex(edge,
            _PlanarConstructions::midpoint(startVertexRef->point(), endVertexRef->point()));
    } else {
      // startVertex only is a cluster
      startVertexHasACluster = TRUE;
      return maybeSnapToExistingVertex(edge,
          splitAtConcentricShell(startVertexRef, endVertexRef, startCluster));
    }
  } else
  if( clusters.getCluster(endVertexRef,startVertexRef,endCluster,endClusterIndex) ){
    // endVertex only is a cluster
    endVertexHasACluster = TRUE;
    return maybeSnapToExistingVertex(edge,
        splitAtConcentricShell(endVertexRef, startVertexRef, endCluster));
  } else {
    // no cluster

    return _EncroachedSubsegmentsLevelBase::refinementPointImpl(edge);
  }
}

void
_EncroachedSubsegmentsLevelBaseWithClusters::
afterInsertionImpl(const VertexHandle& vRef)
{
  _EncroachedSubsegmentsLevelBase::afterInsertionImpl(vRef);
  if( startVertexHasACluster )
    clusters.updateCluster(startCluster,startClusterIndex,
                           startVertexRef,endVertexRef,vRef,clusterSplit);
  if( endVertexHasACluster )
    clusters.updateCluster(endCluster,endClusterIndex,
                           endVertexRef,startVertexRef,vRef,clusterSplit);
}

_RefinementPointStatus
_EncroachedSubsegmentsLevelBaseWithClusters::
checkRefinementPointImpl(const Point& p,
                         Zone& z)
{
  _RefinementPointStatus status = PERMITTED;

  // r_g^2. p is the circumcenter of zone.parentFace.
  const double squaredRg = shortestEdgeSquaredLength(z.getParentFace());

  for(long k = 0; k < z.getBoundaryEdges().size(); ++k)
    {
      /// ARENA: face of the `_CompactContainer` of the triangulation; valid until it is erased.
      const FaceHandle fhRef = z.getBoundaryEdges().get(k).getFirst();
      const int i = z.getBoundaryEdges().get(k).getSecond();

      if(fhRef->isConstrained(i) &&
         encroachmentCriterion.isEncroached(constrainedTriangulation, fhRef, i, p))
        {
          /// ARENA: vertex of the `_CompactContainer` of the triangulation; valid until it is
          /// erased.
          const VertexHandle v1Ref = fhRef->vertex( constrainedTriangulation.cw (i));
          /// ARENA: vertex of the `_CompactContainer` of the triangulation; valid until it is
          /// erased.
          const VertexHandle v2Ref = fhRef->vertex( constrainedTriangulation.ccw(i));

          status = REJECTED;

          BOOLEAN v1HasACluster = clusters.getCluster(v1Ref,v2Ref,startCluster,startClusterIndex);
          BOOLEAN v2HasACluster = clusters.getCluster(v2Ref,v1Ref,endCluster,endClusterIndex);

          /// BORROW: `endCluster`, `startCluster`; valid in this function; never deleted here.
          const Cluster* edgeClusterRef = v2HasACluster ? &endCluster : &startCluster;
          if( isSplitPermitted(v1HasACluster, v2HasACluster, *edgeClusterRef, squaredRg) )
            addEncroachedSubsegment(v1Ref, v2Ref);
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

  const BOOLEAN conditionA = cluster.getSquaredRmin() >= squaredRg;
  return conditionA;
}

double
_EncroachedSubsegmentsLevelBaseWithClusters::
shortestEdgeSquaredLength(FaceHandle fRef)
{
  const Point& pa = (fRef->vertex(0))->point();
  const Point& pb = (fRef->vertex(1))->point();
  const Point& pc = (fRef->vertex(2))->point();

  double a, b, c;
  a = _PlanarConstructions::squaredDistance(pb, pc);
  b = _PlanarConstructions::squaredDistance(pc, pa);
  c = _PlanarConstructions::squaredDistance(pa, pb);

  const double smallest = c < b ? c : b;
  return smallest < a ? smallest : a;
}

_EncroachedSubsegmentsLevelBaseWithClusters::Point
_EncroachedSubsegmentsLevelBaseWithClusters::
splitAtConcentricShell(VertexHandle vaRef, VertexHandle vbRef, const Cluster& c) const
{
  ((_EncroachedSubsegmentsLevelBaseWithClusters*)this)->clusterSplit = TRUE;

  const Point& a = vaRef->point();
  const Point& b = vbRef->point();

  if( c.isReduced() ) {
    return _PlanarConstructions::midpoint(a, b);
  }
  else
    {
      const Point midpoint = _PlanarConstructions::midpoint(a, b);

      Vector2Dd shellRadiusVector = midpoint.subtract(a).multiply(
          Math::sqrt(c.getMinimumSquaredLength() /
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
