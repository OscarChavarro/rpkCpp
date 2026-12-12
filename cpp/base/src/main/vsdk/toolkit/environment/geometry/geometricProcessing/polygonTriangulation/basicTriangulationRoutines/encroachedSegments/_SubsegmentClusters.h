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

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/planar/_PlanarConstructions.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/planar/_PlanarPredicates.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/encroachedSegments/_FilterCirculator.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/triangulationDataStructure/_HandleMap.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/triangulationDataStructure/_HandlePair.h"

/** Filter of the edges around a vertex: only the constrained ones are part of the clusters. */
template <class Tr>
class _IsEdgeConstrained {
  const Tr* triangulation;
public:
  typedef typename Tr::EdgeCirculator EdgeCirculator;

  _IsEdgeConstrained(const Tr& triangulation) : triangulation(&triangulation)
  {}

  bool operator()(const EdgeCirculator& ec) const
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
template <class Tr>
class _SubsegmentClusters
{
  typedef typename Tr::VertexHandle          VertexHandle;
  typedef typename Tr::Point                  Point;
  typedef typename Tr::EdgeCirculator EdgeCirculator;

  /**
   *  Special type: filtered circulator that returns only constrained
   *  edges.
   */
  typedef _FilterCirculator<EdgeCirculator,
                            _IsEdgeConstrained<Tr> >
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
  struct Cluster {
    bool reduced ; ///< Is the cluster reduced?

    /// the two vertices defining the smallest angle in the cluster.
    _HandlePair<VertexHandle, VertexHandle> smallestAngle;

    /**
     * Square of r_min from section [SHEW2000].6, that is the minimum insertion radius of the
     * vertices that would be added if all the edges of the cluster were split: the length of the
     * shortest edge that would appear between them.
     */
    double squaredRmin; // squaredRmin has no meaning if reduced=false
    double minimumSquaredLength; ///< Of the edges of the cluster.

    /** Vertex of the cluster. */
    struct Member {
      VertexHandle vertex;
      bool reduced; ///< Has the corresponding segment already been split?
    };
    java::ArrayList<Member> members;

    /** Position of `v` among the members, or -1 if it is not one of them. */
    long indexOf(const VertexHandle v) const {
      for(long i = 0; i < members.size(); ++i) {
        if(members.get(i).vertex == v)
          return i;
      }
      return -1;
    }

    /** Adds `v` if it is not a member yet. */
    void setReduced(const VertexHandle v, const bool b) {
      const long i = indexOf(v);
      if(i < 0)
        members.add(Member{v, b});
      else
        members.get(i).reduced = b;
    }

    bool areAllMembersReduced() const {
      for(long i = 0; i < members.size(); ++i) {
        if(!members.get(i).reduced)
          return false;
      }
      return true;
    }

    bool isReduced() const {
      return reduced;
    }
  };
private:
  /** \name Clusters associated types */

  typedef java::ArrayList<Cluster> ClusterList;
  typedef _HandleMap<VertexHandle, ClusterList> ClusterMap;

private:
  /* --- protected data --- */

  Tr& triangulation; /**< The triangulation itself. */

  /**
   * Map `VertexHandle -> list of Cluster`
   * Each vertex can have several clusters.
   */
  ClusterMap clusterMap;

public:
  _SubsegmentClusters(Tr& triangulation) : triangulation(triangulation)
  {
  }

  /** For all vertices, calls createClustersOfVertex(). */
  void createClusters() {
    clusterMap.clear();
    for(typename Tr::FiniteVerticesIterator vit = triangulation.finiteVerticesBegin();
        vit != triangulation.finiteVerticesEnd();
        vit++)
    {
      createClustersOfVertex(vit);
    }
  }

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
                        Cluster c = Cluster());

public:
  /** \name Functions to manage clusters during the refinement process. */

  /**
   * Updates the cluster of `[va,vb]`, putting `vm` instead of `vb`.
   * If reduction=false, the edge [va,vm] is not set reduced.
   */
  void updateCluster(Cluster& c, long it,
                     const VertexHandle va, const VertexHandle vb,
                     const VertexHandle vm,
                     bool reduction = true);

  /**
   * Returns the cluster of `[va,vb]` in `c` and return true
   * if it is in a cluster. Returns also in `it` its position
   * among the clusters of `va`.
   */
  bool getCluster(const VertexHandle va, const VertexHandle vb,
                  Cluster& c, long& it);

  /** \name Auxiliary functions that return a boolean. */

  /**
   * Tells if the angle <pleft, pmiddle, pright> is less than 60 degrees.
   * Uses squaredCosineOfAngleTimes4() and used by
   * createClustersOfVertex().
   */
  bool isSmallAngle(const Point& pleft,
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

template <typename Tr>
void _SubsegmentClusters<Tr>::
updateCluster(Cluster& c, long it, VertexHandle va,
              VertexHandle vb, VertexHandle vm, bool reduction)
{
  clusterMap.get(va).remove(it);

  const long vbIndex = c.indexOf(vb);
  if(vbIndex >= 0)
    c.members.remove(vbIndex);
  c.setReduced(vm, reduction);

  if(false == reduction) {
    for(long i = 0; i < c.members.size(); ++i)
      c.members.get(i).reduced = false;
  }

  if(vb==c.smallestAngle.first)
    c.smallestAngle.first = vm;
  if(vb==c.smallestAngle.second)
    c.smallestAngle.second = vm;

  double l = _PlanarConstructions::squaredDistance(va->point(),vm->point());
  if(l<c.minimumSquaredLength)
    c.minimumSquaredLength = l;

  if(!c.isReduced() && c.areAllMembersReduced())
    c.reduced = true;

  // "Because all the subsegments in the cluster have the same length, r_min depends upon the
  // smallest angle in the subsegment cluster" (section [SHEW2000].6). It is half of the distance
  // between the ends of the two edges that form that angle.
  if(c.isReduced())
    c.squaredRmin =
        _PlanarConstructions::squaredDistance(c.smallestAngle.first->point(), c.smallestAngle.second->point()) / 4;
  clusterMap.get(va).add(c);
}

template <typename Tr>
bool _SubsegmentClusters<Tr>::
getCluster(VertexHandle va, VertexHandle vb, Cluster& c,
           long& it)
{
  const ClusterList& clusters = clusterMap.get(va);

  for(it = 0; it < clusters.size(); ++it)
    {
      if(clusters.get(it).indexOf(vb) >= 0) {
        c = clusters.get(it);
        return true;
      }
    }
  return false;
}

/**
 * Goes around the vertex, and groups the consecutive constrained edges that form angles of less
 * than 60 degrees. It is the definition of section [RINE2007].4.1, where "two consecutive edges in
 * a cluster form an angle smaller than 60 degrees", and it gives the same sets as the one of
 * section [SHEW2000].6. The last part joins the cluster that is open at the end of the turn with
 * the one of its beginning.
 */
template <typename Tr>
void _SubsegmentClusters<Tr>::
createClustersOfVertex(const VertexHandle v)
{
  _IsEdgeConstrained<Tr> test(triangulation);

  ConstrainedEdgeCirculator begin(triangulation.incidentEdges(v),test);

  // This circulator represents all constrained edges around the
  // vertex v. An edge [v,v'] is represented by the vertex v'.

  if(begin == 0) return; // if there is only one vertex

  ConstrainedEdgeCirculator
    current(begin), next(begin), clusterBegin(begin);
  ++next; // next is always just after current.
  if(current == next) return;

  bool inACluster = false;
  do
    {
      if(isSmallAngle(target(current)->point(), v->point(),
                      target(next)->point()))
        {
          if(!inACluster)
            {
              // at this point, current is the beginning of a cluster
              inACluster = true;
              clusterBegin = current;
            }
        }
      else {
        if(inACluster)
          {
            // at this point, current is the end of a cluster and
            // clusterBegin is its beginning
            constructCluster(v, clusterBegin, current);
            inACluster = false;
          }
      }
      current = next;
      ++next;
    } while( current!=begin );
  if(inACluster)
    {
      Cluster c;
      long it;
      if(getCluster(v, target(begin), c, it))
        {
          // get the cluster and erase it from the clusters map
          clusterMap.get(v).remove(it);
          constructCluster(v, clusterBegin, begin, c);
        }
      else
        constructCluster(v, clusterBegin, current);
    }
}

/**
 * Creates a cluster with the edges from `begin` to `end`, or adds them to `c`. It finds the
 * smallest angle, that gives r_min (section [SHEW2000].6), and the length of the shortest edge,
 * that is the unit of its shells.
 */
template <typename Tr>
void _SubsegmentClusters<Tr>::
constructCluster(VertexHandle v,
                 const ConstrainedEdgeCirculator& begin,
                 const ConstrainedEdgeCirculator& end,
                 Cluster c)
{
  if(c.members.isEmpty())
    {
      c.reduced = false;
      // c.squaredRmin is not initialized because
      // reduced=false!
      c.minimumSquaredLength =
        _PlanarConstructions::squaredDistance(v->point(), target(begin)->point());
      ConstrainedEdgeCirculator second(begin);
      ++second;
      c.smallestAngle.first = target(begin);
      c.smallestAngle.second = target(second);
    }

  const bool allEdgesInCluster = (begin == end); // tell if all incident edges
                                              // are in the cluster
  const Point& vp = v->point();

  double greatestCosine =
    squaredCosineOfAngleTimes4(c.smallestAngle.first->point(),
                               v->point(),
                               c.smallestAngle.second->point());

  bool oneFullLoopIsNeeded = allEdgesInCluster;

  bool stop = false;
  ConstrainedEdgeCirculator circ(begin);
  ConstrainedEdgeCirculator next(begin);
  while(!stop)
  {
    c.setReduced(target(circ), false);
    double l = _PlanarConstructions::squaredDistance(vp,
                                        target(circ)->point());
    c.minimumSquaredLength =
      c.minimumSquaredLength < l ? c.minimumSquaredLength : l;

    if(circ!=end || oneFullLoopIsNeeded)
    {
      double cosine =
        squaredCosineOfAngleTimes4(target(circ)->point(),
                                   v->point(),
                                   target(next)->point());
      if(cosine>greatestCosine)
      {
        greatestCosine = cosine;
        c.smallestAngle.first = target(circ);
        c.smallestAngle.second = target(next);
      }
    }

    if(oneFullLoopIsNeeded) {
      oneFullLoopIsNeeded = false;
    } else {
      stop = (circ == end);
    }
    ++circ;
    ++next;
  }

  clusterMap.get(v).add(c);
}

/**
 * Whether two edges are in the same cluster, that is, they form an angle of less than 60 degrees
 * (section [SHEW2000].6): its cosine is larger than 1/2, so 4 cos^2 > 1.
 */
template <typename Tr>
bool _SubsegmentClusters<Tr>::
isSmallAngle(const Point& pleft,
             const Point& pmiddle,
             const Point& pright) const
{
  if( _PlanarPredicates::angle(pleft, pmiddle, pright) < 0 )
    return false;
  if( _PlanarPredicates::orientation(pmiddle,pleft,pright) < 0)
    return false;

  double squaredCosineTimes4 = squaredCosineOfAngleTimes4(pleft, pmiddle,
                                                 pright);

  if(squaredCosineTimes4 > 1)
    {
      return true; //the same cluster
    }
  else
    {
      return false; //another cluster
    }
}

template <typename Tr>
double
_SubsegmentClusters<Tr>::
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

#endif // CGAL_SUBSEGMENT_CLUSTERS_H
