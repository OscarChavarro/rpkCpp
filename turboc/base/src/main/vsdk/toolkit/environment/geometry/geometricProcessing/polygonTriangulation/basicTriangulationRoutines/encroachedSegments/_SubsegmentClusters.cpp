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

#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/planar/_PlanarConstructions.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/planar/_PlanarPredicates.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/encroachedSegments/_SubsegmentClusters.h"

_SubsegmentClusters::
_SubsegmentClusters(_ConstrainedMesh& tr)
  : triangulation(tr), clusterMap(ClusterList())
{
}

long
_SubsegmentClusters::Cluster::
indexOf(const VertexHandle vRef) const
{
  for(long i = 0; i < members.size(); ++i) {
    if(members.get(i).getVertex() == vRef)
      return i;
  }
  return -1;
}

void
_SubsegmentClusters::Cluster::
setReduced(const VertexHandle vRef, const BOOLEAN b)
{
  const long i = indexOf(vRef);
  if(i < 0)
    members.add(Member(vRef, b));
  else
    members.get(i).setReduced(b);
}

BOOLEAN
_SubsegmentClusters::Cluster::
areAllMembersReduced() const
{
  for(long i = 0; i < members.size(); ++i) {
    if(!members.get(i).isReduced())
      return FALSE;
  }
  return TRUE;
}

void
_SubsegmentClusters::
createClusters()
{
  clusterMap.clear();
  for(_Triangulation2::FiniteVerticesIterator vit = triangulation.finiteVerticesBegin();
      vit != triangulation.finiteVerticesEnd();
      vit++)
  {
    createClustersOfVertex((VertexHandle)vit);
  }
}

void
_SubsegmentClusters::
updateCluster(Cluster& c, long it, VertexHandle vaRef,
              VertexHandle vbRef, VertexHandle vmRef, BOOLEAN reduction)
{
  clusterMap.get(vaRef).remove(it);

  const long vbIndex = c.indexOf(vbRef);
  if(vbIndex >= 0)
    c.getMembers().remove(vbIndex);
  c.setReduced(vmRef, reduction);

  if(!reduction) {
    for(long i = 0; i < c.getMembers().size(); ++i)
      c.getMembers().get(i).setReduced(FALSE);
  }

  if(vbRef==c.getSmallestAngle().getFirst())
    c.getSmallestAngle().setFirst(vmRef);
  if(vbRef==c.getSmallestAngle().getSecond())
    c.getSmallestAngle().setSecond(vmRef);

  double l = _PlanarConstructions::squaredDistance(vaRef->point(),vmRef->point());
  if(l<c.getMinimumSquaredLength())
    c.setMinimumSquaredLength(l);

  if(!c.isReduced() && c.areAllMembersReduced())
    c.setReduced(TRUE);

  // "Because all the subsegments in the cluster have the same length, r_min depends upon the
  // smallest angle in the subsegment cluster" (section [SHEW2000].6). It is half of the distance
  // between the ends of the two edges that form that angle.
  if(c.isReduced())
    c.setSquaredRmin(_PlanarConstructions::squaredDistance(c.getSmallestAngle().getFirst()->point(), c.getSmallestAngle().getSecond()->point()) / 4);
  clusterMap.get(vaRef).add(c);
}

BOOLEAN
_SubsegmentClusters::
getCluster(VertexHandle vaRef, VertexHandle vbRef, Cluster& c,
           long& it)
{
  const ClusterList& clusters = clusterMap.get(vaRef);

  for(it = 0; it < clusters.size(); ++it)
    {
      if(clusters.get(it).indexOf(vbRef) >= 0) {
        c = clusters.get(it);
        return TRUE;
      }
    }
  return FALSE;
}

/**
 * Goes around the vertex, and groups the consecutive constrained edges that form angles of less
 * than 60 degrees. It is the definition of section [RINE2007].4.1, where "two consecutive edges in
 * a cluster form an angle smaller than 60 degrees", and it gives the same sets as the one of
 * section [SHEW2000].6. The last part joins the cluster that is open at the end of the turn with
 * the one of its beginning.
 */
void
_SubsegmentClusters::
createClustersOfVertex(const VertexHandle vRef)
{
  _IsEdgeConstrained test(triangulation);

  ConstrainedEdgeCirculator begin(triangulation.incidentEdges(vRef),test);

  // This circulator represents all constrained edges around the
  // vertex v. An edge [v,v'] is represented by the vertex v'.

  if(begin.isEmpty()) return; // if there is only one vertex

  ConstrainedEdgeCirculator
    current(begin), next(begin), clusterBegin(begin);
  ++next; // next is always just after current.
  if(current == next) return;

  BOOLEAN inACluster = FALSE;
  do
    {
      if(isSmallAngle(target(current)->point(), vRef->point(),
                      target(next)->point()))
        {
          if(!inACluster)
            {
              // at this point, current is the beginning of a cluster
              inACluster = TRUE;
              clusterBegin = current;
            }
        }
      else {
        if(inACluster)
          {
            // at this point, current is the end of a cluster and
            // clusterBegin is its beginning
            constructCluster(vRef, clusterBegin, current, Cluster());
            inACluster = FALSE;
          }
      }
      current = next;
      ++next;
    } while( current!=begin );
  if(inACluster)
    {
      Cluster c;
      long it;
      if(getCluster(vRef, target(begin), c, it))
        {
          // get the cluster and erase it from the clusters map
          clusterMap.get(vRef).remove(it);
          constructCluster(vRef, clusterBegin, begin, c);
        }
      else
        constructCluster(vRef, clusterBegin, current, Cluster());
    }
}

/**
 * Creates a cluster with the edges from `begin` to `end`, or adds them to `c`. It finds the
 * smallest angle, that gives r_min (section [SHEW2000].6), and the length of the shortest edge,
 * that is the unit of its shells.
 */
void
_SubsegmentClusters::
constructCluster(VertexHandle vRef,
                 const ConstrainedEdgeCirculator& begin,
                 const ConstrainedEdgeCirculator& end,
                 Cluster c)
{
  if(c.getMembers().isEmpty())
    {
      c.setReduced(FALSE);
      // c.squaredRmin is not initialized because
      // reduced=false!
      c.setMinimumSquaredLength(_PlanarConstructions::squaredDistance(vRef->point(), target(begin)->point()));
      ConstrainedEdgeCirculator second(begin);
      ++second;
      c.getSmallestAngle().setFirst(target(begin));
      c.getSmallestAngle().setSecond(target(second));
    }

  const BOOLEAN allEdgesInCluster = (begin == end); // tell if all incident edges
                                              // are in the cluster
  const Point& vp = vRef->point();

  double greatestCosine =
    squaredCosineOfAngleTimes4(c.getSmallestAngle().getFirst()->point(),
                               vRef->point(),
                               c.getSmallestAngle().getSecond()->point());

  BOOLEAN oneFullLoopIsNeeded = allEdgesInCluster;

  BOOLEAN stop = FALSE;
  ConstrainedEdgeCirculator circ(begin);
  ConstrainedEdgeCirculator next(begin);
  while(!stop)
  {
    c.setReduced(target(circ), FALSE);
    double l = _PlanarConstructions::squaredDistance(vp,
                                        target(circ)->point());
    c.setMinimumSquaredLength(c.getMinimumSquaredLength() < l ? c.getMinimumSquaredLength() : l);

    if(circ!=end || oneFullLoopIsNeeded)
    {
      double cosine =
        squaredCosineOfAngleTimes4(target(circ)->point(),
                                   vRef->point(),
                                   target(next)->point());
      if(cosine>greatestCosine)
      {
        greatestCosine = cosine;
        c.getSmallestAngle().setFirst(target(circ));
        c.getSmallestAngle().setSecond(target(next));
      }
    }

    if(oneFullLoopIsNeeded) {
      oneFullLoopIsNeeded = FALSE;
    } else {
      stop = (circ == end);
    }
    ++circ;
    ++next;
  }

  clusterMap.get(vRef).add(c);
}

/**
 * Whether two edges are in the same cluster, that is, they form an angle of less than 60 degrees
 * (section [SHEW2000].6): its cosine is larger than 1/2, so 4 cos^2 > 1.
 */
BOOLEAN
_SubsegmentClusters::
isSmallAngle(const Point& pleft,
             const Point& pmiddle,
             const Point& pright) const
{
  if( _PlanarPredicates::angle(pleft, pmiddle, pright) < 0 )
    return FALSE;
  if( _PlanarPredicates::orientation(pmiddle,pleft,pright) < 0)
    return FALSE;

  double squaredCosineTimes4 = squaredCosineOfAngleTimes4(pleft, pmiddle,
                                                 pright);

  if(squaredCosineTimes4 > 1)
    {
      return TRUE; //the same cluster
    }
  else
    {
      return FALSE; //another cluster
    }
}

double
_SubsegmentClusters::
squaredCosineOfAngleTimes4(const Point& pb, const Point& pa,
                           const Point& pc) const
{
  const double
    a = _PlanarConstructions::squaredDistance(pb, pc),
    b = _PlanarConstructions::squaredDistance(pa, pb),
    c = _PlanarConstructions::squaredDistance(pa, pc);

  const double num = a-(b+c);

  return (num*num)/(b*c);
}
