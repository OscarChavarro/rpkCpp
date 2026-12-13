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

#ifndef CGAL_ENCROACHED_SUBSEGMENTS_LEVEL_BASE_H
#define CGAL_ENCROACHED_SUBSEGMENTS_LEVEL_BASE_H

#include "java/util/ArrayDeque.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/VSDKFatalException.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/planar/_PlanarConstructions.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/planar/_PlanarPredicates.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/mesherLevel/_MesherLevelDefaultImplementations.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/mesherLevel/_FilteredQueueContainer.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/mesherLevel/_TriangulationMesherLevelTraits2.h"

/** This class defines several auxiliary types for `_EncroachedSubsegmentsLevelBase`. */
template <typename Tr>
struct _EncroachedSubsegmentsLevelBaseTypes
{
  typedef typename Tr::VertexHandle VertexHandle;

  typedef _HandlePair<VertexHandle,
                     VertexHandle> ConstrainedEdge;

  /** Object predicate that tests if a given `ConstrainedEdge` is
      really an edge of the triangulation and is constrained.
      It is the condition "if s is still an edge of T" of the subroutine
      SplitEncroachedSubsegments, line 38 of figure [SHEW2002].39.
  */
  class IsAConstrainedEdge {
    const Tr& triangulation;
    typename Tr::FaceHandle face;
    int edgeIndex;
  public:
    typedef typename Tr::Edge ResultType;

    /** \param triangulation points to the triangulation. */
    explicit IsAConstrainedEdge(const Tr& triangulation)
      : triangulation(triangulation), edgeIndex(-1) {}

    bool operator()(const ConstrainedEdge& ce)
    {
      return triangulation.isEdge(ce.first, ce.second, face,edgeIndex) &&
        face->isConstrained(edgeIndex);
    }

    ResultType
    result() const
    {
      return typename Tr::Edge(face, edgeIndex);
    }
  };

  typedef _FilteredQueueContainer<
    ConstrainedEdge,
    IsAConstrainedEdge> DefaultContainer;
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
 * \param Tr The type of the triangulation.
 */
template <typename Tr>
struct _DiametralCircleCriterion
{
  typedef typename Tr::VertexHandle VertexHandle;
  typedef typename Tr::FaceHandle FaceHandle;
  typedef typename Tr::Point Point;

  /** Whether the edge (`fh`, `i`) is encroached by the vertices that are opposite to it. */
  bool isEncroached(const Tr& tr,
                    const FaceHandle& fh,
                    const int i) const
  {
    const VertexHandle& va = fh->vertex(tr. cw(i));
    const VertexHandle& vb = fh->vertex(tr.ccw(i));

    const VertexHandle& vi = fh->vertex(i);
    const VertexHandle& mvi = tr.tds().mirrorVertex(fh, i);

    return ( !tr.isInfinite(vi) &&
             isEncroached(tr, va, vb, vi->point()) )
           ||
           ( !tr.isInfinite(mvi) &&
             isEncroached(tr, va, vb, mvi->point()) );
  }

  /** The same test for the edge (`va`, `vb`). */
  bool isEncroached(const Tr& tr,
                    const VertexHandle& va,
                    const VertexHandle& vb) const
  {
    FaceHandle fh;
    int i = 0;
    tr.isEdge(va, vb, fh, i);

    return isEncroached(tr, fh, i);
  }

  /**
   * Tests if the point `p` encroaches upon the edge (`fh`, `i`).
   */
  bool isEncroached(const Tr& tr,
                    const FaceHandle& fh,
                    const int i,
                    const Point& p) const
  {
    return isEncroached(tr,
                        fh->vertex(tr. cw(i)),
                        fh->vertex(tr.ccw(i)),
                        p);
  }

  /**
   * Tests if the point `p` encroaches upon the edge (`va`, `vb`): it sees the edge with an obtuse
   * angle.
   */
  bool isEncroached(const Tr&,
                    const VertexHandle& va,
                    const VertexHandle& vb,
                    const Point& p) const
  {
    return _PlanarPredicates::angle(va->point(), p, vb->point()) < 0;
  }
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
class _EncroachedSubsegmentsLevelBase :
    public Container,
    public _NoOwnRefinementPointCheck
{
public:
  typedef typename Tr::FiniteEdgesIterator FiniteEdgesIterator;
  typedef typename Tr::FaceCirculator FaceCirculator;

  typedef typename Tr::VertexHandle VertexHandle;
  typedef typename Tr::FaceHandle FaceHandle;
  typedef typename Tr::Edge Edge;
  typedef typename Tr::Point Point;

  typedef _TriangulationMesherLevelTraits2<Tr> TriangulationTraits;

  typedef typename TriangulationTraits::Zone Zone;

  typedef typename _EncroachedSubsegmentsLevelBaseTypes<Tr>::ConstrainedEdge
                               ConstrainedEdge;

  /**
   * Edge that is being split, and whether the faces at each side of it are in the domain.
   * `_EncroachedSubsegmentsLevelVisitor` stores it here, because the visitors are copied.
   */
  struct SplitSubsegment {
    VertexHandle startVertex, endVertex;
    bool isLeftInDomain, isRightInDomain;

    SplitSubsegment() : startVertex(), endVertex(), isLeftInDomain(false), isRightInDomain(false) {}
  };

  const SplitSubsegment& getSplitSubsegment() const { return splitSubsegment; }
  void setSplitSubsegment(const SplitSubsegment& subsegment) { splitSubsegment = subsegment; }

protected:
  /* --- protected data --- */

  Tr& constrainedTriangulation; /**< The triangulation itself. */

  /** Predicates to filter edges. */
  typedef typename _EncroachedSubsegmentsLevelBaseTypes<Tr>
     ::IsAConstrainedEdge IsAConstrainedEdge;

  const IsAConstrainedEdge isAConstrainedEdge;

  /** Says which edges are encroached. */
  EncroachmentCriterion encroachmentCriterion{};

  VertexHandle startVertex, endVertex;

  bool isTriangleOversized = false;

  SplitSubsegment splitSubsegment;
  //@}

  /** Lines 3 to 5 of figure [SHEW2002].38: the edges that are encroached at the beginning. */
  void scanSubsegments()
  {
    if(constrainedTriangulation.dimension() < 2)
      return;

    // general case (no constraint hierarchy)

    for(FiniteEdgesIterator ei = constrainedTriangulation.finiteEdgesBegin();
        ei != constrainedTriangulation.finiteEdgesEnd();
        ++ei)
    {
      if(ei->first->isConstrained(ei->second) &&
         encroachmentCriterion.isEncroached(constrainedTriangulation, ei->first, ei->second) )
      {
        addEncroachedSubsegment(*ei);
      }
    }
  }

  public:
  /** \name CONSTRUCTORS */

  _EncroachedSubsegmentsLevelBase(Tr& constrainedTriangulation) :
    Container(IsAConstrainedEdge(constrainedTriangulation)),
    constrainedTriangulation(constrainedTriangulation), isAConstrainedEdge(constrainedTriangulation)
  {
  }

  /** \name HELPING FUNCTIONS */

  // void clear() // implemented in the Container base class

  /**
   * Whether the face that is being refined is too large: condition B of section [SHEW2002].6.3.
   */
  void setTriangleOversized(bool b)
  {
    isTriangleOversized = b; // used in _EncroachedSubsegmentsLevelBaseWithClusters
  }

  /** \name Functions that this level must declare. */

  Tr& triangulationRefImpl()
  {
    return constrainedTriangulation;
  }

  bool isFlippable(FaceHandle fh, int i) const
  {
    bool result = constrainedTriangulation.isFlippable(fh, i);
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
  Zone conflictsZoneImpl(const Point& p, const Edge& edge)
  {
    Zone zone;

    const auto f = edge.first;
    const auto i = edge.second;
    const auto va = f->vertex(Tr::ccw(i));
    const auto vb = f->vertex(Tr:: cw(i));

    const FaceHandle n = f->neighbor(i);

    // A refinement point may have snapped to a vertex opposite the edge.
    // Locate it locally first: in a nearly flat configuration the general
    // walk may end in an overlapping face despite the exact vertex match.
    const FaceHandle adjacent[2] = {f, n};
    bool foundVertex = false;
    for(int side = 0; side < 2 && !foundVertex; ++side) {
      for(int vertex = 0; vertex < 3; ++vertex) {
        const VertexHandle candidate = adjacent[side]->vertex(vertex);
        if(!triangulationRefImpl().isInfinite(candidate) && candidate->point() == p) {
          zone.locatedFace = adjacent[side];
          zone.locatedIndex = vertex;
          zone.locateType = Tr::VERTEX;
          foundVertex = true;
          break;
        }
      }
    }
    if(!foundVertex) {
      zone.locatedFace = triangulationRefImpl().locate(p, zone.locateType,
                                                       zone.locatedIndex, edge.first);
    }

    const bool fDoesConflict = (zone.locateType == Tr::EDGE) ||
      triangulationRefImpl().testConflict(p, f);

    const bool nDoesConflict = (zone.locateType == Tr::EDGE) ||
      triangulationRefImpl().testConflict(p, n);

    if(zone.locateType == Tr::VERTEX) {
      const auto v = zone.locatedFace->vertex(zone.locatedIndex);
      // restore the constrained Delaunay property by edge flips around v
      { // first: flip edges incident to v
        auto fh = v->face();
        const auto start = fh;
        do {
          int i = Tr::cw(fh->index(v));
          auto w = fh->vertex(Tr::cw(i));
          if(w == va || w == vb) {
            // do not flip the edges [va, v] and [vb, v]
            break;
          }
          if(isFlippable(fh, i)) {
            triangulationRefImpl().flip(fh, i);
            zone.edgesToFlip.add(Edge(fh, i));
            fh = fh->neighbor(i);
            i = Tr::cw(fh->index(v));
          }
          fh = fh->neighbor(i);
        } while(fh != start);
      }
      // then collect the conflict zone by a BFS, trying to flip edges around v
      java::ArrayDeque<Edge> edgesToFlip;
      auto circ = triangulationRefImpl().incidentFaces(v), done(circ);
      do {
        zone.faces.add(circ);
        const int i = circ->index(v);
        if(isFlippable(circ, i)) {
          edgesToFlip.push(Edge(circ, i));
        } else {
          zone.boundaryEdges.add(Edge(circ, i));
        }
      } while(++circ != done);

      while(!edgesToFlip.isEmpty()) {
        const Edge edgeToFlip = edgesToFlip.peekFirst();
        const FaceHandle f = edgeToFlip.first;
        const int i = edgeToFlip.second;

        const auto n = f->neighbor(i);
        zone.faces.add(n);
        triangulationRefImpl().flip(f, i);
        zone.edgesToFlip.add(Edge(f, i));
        if(!isFlippable(f, i)) {
          edgesToFlip.pop();
        } else {
          zone.boundaryEdges.add(Edge(f, i));
        }

        const auto ni = n->index(f->vertex(i));
        if(isFlippable(n, ni)) {
          edgesToFlip.push(Edge(n, ni));
        } else {
          zone.boundaryEdges.add(Edge(n, ni));
        }
      }
      for(long k = zone.edgesToFlip.size() - 1; k >= 0; --k)
      {
        const FaceHandle f = zone.edgesToFlip.get(k).first;
        const int i = zone.edgesToFlip.get(k).second;
        auto newI = i;
        for(int turn = 0; turn < 3 + 8; ++turn) {
          newI = Tr::ccw(newI);
          triangulationRefImpl().flip(f, newI);
        }
      }
      return zone;
    }

    if(!fDoesConflict && !nDoesConflict) {
      return zone;
    }

    if(fDoesConflict) {
       zone.faces.add(f);
    }

    const int ni = triangulationRefImpl().tds().mirrorIndex(f, i);

    if(nDoesConflict) {
       zone.faces.add(n);
       if(!fDoesConflict) {
         zone.boundaryEdges.add(Edge(f, i));
       }
    } else {
      zone.boundaryEdges.add(Edge(n, ni));
    }

    if(fDoesConflict) {
      triangulationRefImpl().propagateConflicts(p,f,Tr::ccw(i),zone.faces,zone.boundaryEdges);
      triangulationRefImpl().propagateConflicts(p,f,Tr:: cw(i),zone.faces,zone.boundaryEdges);
    }

    if(nDoesConflict) {
      triangulationRefImpl().propagateConflicts(p,n,Tr::ccw(ni),zone.faces,zone.boundaryEdges);
      triangulationRefImpl().propagateConflicts(p,n,Tr:: cw(ni),zone.faces,zone.boundaryEdges);
    }
    return zone;
  }

  /** Second part of the Bowyer-Watson insertion: joins the boundary of the hole with p. */
  VertexHandle insertImpl(const Point& p, Zone& zone)
  {
    if( zone.locateType == Tr::VERTEX ) {
      for(long k = 0; k < zone.edgesToFlip.size(); ++k) {
        const Edge& edgeToFlip = zone.edgesToFlip.get(k);
        triangulationRefImpl().flip(edgeToFlip.first, edgeToFlip.second);
      }
      return zone.locatedFace->vertex(zone.locatedIndex);
    }
    auto v = triangulationRefImpl().starHole(p, zone.boundaryEdges, zone.faces);
    return v;
  }

  /** Scans all constrained edges and put them in the queue if they are
      encroached. It is the primitive scan_triangulation of section
      [RINE2007].3.1. */
  void scanTriangulationImpl()
  {
    this->clear();
    scanSubsegments();
  } // end scanTriangulationImpl()

  /** Tells if the queue of encroached subsegments is empty or not. */
  //  bool isToBeRefinedEmptyImpl() // implemented in the
                                              //  Container base class

  /** Get the next encroached subsegment. */
  // Edge getNextElementImpl() // implemented in the Container base class

  /** Pop the first edge of the queue. */
  // void popNextElementImpl() // implemented in the Container base class

  /** This version computes the refinement point without handling
      clusters. The refinement point of an edge is just the middle point of
      the segment, as in the subroutine SplitSeg of section [RUPP1995].2.
      Saves the handles of the edge that will be split.
      This function is overridden in `_EncroachedSubsegmentsLevelBaseWithClusters`.
  */
  Point refinementPointImpl(const Edge& edge)
  {
    startVertex = edge.first->vertex(constrainedTriangulation.cw (edge.second));
    endVertex = edge.first->vertex(constrainedTriangulation.ccw(edge.second));

    auto p = _PlanarConstructions::midpoint(startVertex->point(), endVertex->point());

    return maybeSnapToExistingVertex(edge, p);
  }

  // Vertex that encroaches an edge and its squared distance to it.
  struct EncroachingVertex {
    VertexHandle vertex;
    double squaredDistance;
  };

  // The vertex is null if the edge is not encroached by its neighbors.
  EncroachingVertex getClosestEncroachingVertex(Edge e) const {
    EncroachingVertex result{VertexHandle(), 0};
    _DiametralCircleCriterion<Tr> diametralCircleCriterion{};

    for(int i = 0; i < 2; ++i, e = constrainedTriangulation.mirrorEdge(e)) {
      const FaceHandle c = e.first;
      const int index = e.second;
      if(constrainedTriangulation.isInfinite(c))
        continue;
      auto v = c->vertex(index);
      auto p = v->point();
      if(!diametralCircleCriterion.isEncroached(constrainedTriangulation, c, index, p))
        continue;
      auto va = e.first->vertex(constrainedTriangulation.cw (e.second));
      auto vb = e.first->vertex(constrainedTriangulation.ccw(e.second));
      const _PlanarSegment ab(va->point(), vb->point());
      const double heightSquared = _PlanarConstructions::squaredDistance(p, ab);
      if(result.vertex == VertexHandle() || heightSquared < result.squaredDistance) {
        result = EncroachingVertex{c->vertex(index), heightSquared};
      }
    }
    return result;
  }

  /**
   * Replaces the refinement point by the vertex that encroaches upon the edge, when that vertex is
   * on the edge except for the rounding errors. It avoids new vertices that are almost at the
   * position of another one. It is not in the articles, that have exact coordinates.
   */
  Point maybeSnapToExistingVertex(const Edge& edge, Point p) const {
    {
      auto va = edge.first->vertex(constrainedTriangulation.cw (edge.second));
      auto vb = edge.first->vertex(constrainedTriangulation.ccw(edge.second));

      // When the split is only a few representable coordinates from an
      // opposite vertex, retain that vertex if it also lies on the segment
      // within the same rounding bound. Do not merge either endpoint.
      Edge side = edge;
      const FaceHandle opposite = side.first->neighbor(side.second);
      if(!constrainedTriangulation.testConflict(p, side.first) &&
         !constrainedTriangulation.testConflict(p, opposite)) {
        double bestDistance = _PlanarConstructions::squaredDistance(p, va->point());
        const double endDistance = _PlanarConstructions::squaredDistance(p, vb->point());
        if(endDistance < bestDistance) bestDistance = endDistance;
        Point bestPoint = p;
        bool found = false;
        for(int i = 0; i < 2; ++i, side = constrainedTriangulation.mirrorEdge(side)) {
          if(constrainedTriangulation.isInfinite(side.first)) continue;
          const VertexHandle candidate = side.first->vertex(side.second);
          if(candidate == va || candidate == vb || constrainedTriangulation.isInfinite(candidate)) continue;
          _PlanarBox candidateBox(candidate->point());
          candidateBox.dilate(4);
          _PlanarBox pointBox(p);
          pointBox.dilate(4);
          const double candidateDistance = _PlanarConstructions::squaredDistance(p, candidate->point());
          if(_PlanarPredicates::intersects(candidateBox, _PlanarSegment(va->point(), vb->point())) &&
             pointBox.xMin <= candidateBox.xMax && pointBox.xMax >= candidateBox.xMin &&
             pointBox.yMin <= candidateBox.yMax && pointBox.yMax >= candidateBox.yMin &&
             (candidateDistance < bestDistance || (found && candidateDistance == bestDistance &&
              _PlanarPredicates::compareXY(candidate->point(), bestPoint) < 0))) {
            bestDistance = candidateDistance;
            bestPoint = candidate->point();
            found = true;
          }
        }
        if(found) return bestPoint;
      }

      const EncroachingVertex closestEncroachingVertex = getClosestEncroachingVertex(edge);
      if(closestEncroachingVertex.vertex == VertexHandle()) {
        return p;
      }
      const double edgeLengthSquared = _PlanarConstructions::squaredDistance(va->point(), vb->point());
      if(closestEncroachingVertex.squaredDistance * 10000 > edgeLengthSquared) {
        return p;
      }

      // here, the angle is smaller than approx 0.5 degree, and the distance is very small
      // so we consider that the point is aligned with ab

      _PlanarBox box(closestEncroachingVertex.vertex->point());
      box.dilate(4);
      if(_PlanarPredicates::intersects(box, _PlanarSegment(va->point(), vb->point())))
      {
        p = closestEncroachingVertex.vertex->point();
        return p;
      }
    }
    return p;
  }

  /** Unmark as constrained. */
  void beforeConflictsImpl(const Edge& e, const Point&)
  {
    setConstraintAtBothSides(e, false);
  }

  /** Remark as constrained. */
  void afterNoInsertionImpl(const Edge& e, const Point&, const Zone&)
  {
    setConstraintAtBothSides(e, true);
  }

  /** Does nothing. */
  void beforeInsertionImpl(const Edge&, const Point&, const Zone&)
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
  void afterInsertionImpl(const VertexHandle& v)
  {
    // @todo Perhaps we should remove destroyed edges too.
    // @warning This code has been rewritten!

    FaceCirculator fc = constrainedTriangulation.incidentFaces(v), fcbegin(fc);
    if( fc == 0 ) return;

    do {
      const int i = fc->index(v);
      if( fc->isConstrained(i) &&
          encroachmentCriterion.isEncroached(constrainedTriangulation, fc, i) )
        addEncroachedSubsegment(Edge(fc, i));
      ++fc;
    } while( fc != fcbegin );

    FaceHandle fh;
    int index = 0; // Avoids a warning.
                   // We know that isEdge must return true, and isEdge will assign something to index
                   // but the compiler does not so it will issue a maybe-uninitialized warning

    if(!constrainedTriangulation.isEdge(startVertex, v, fh, index)) {
      throw VSDKFatalException(
        "_EncroachedSubsegmentsLevelBase::afterInsertionImpl(): refinement point did not split the segment");
    }

    FaceHandle otherFace;
    int otherIndex = 0;
    if(!constrainedTriangulation.isEdge(endVertex, v, otherFace, otherIndex)) {
      throw VSDKFatalException(
        "_EncroachedSubsegmentsLevelBase::afterInsertionImpl(): refinement point did not split the segment");
    }

    fh->setConstraint(index, true);
    fh->neighbor(index)->setConstraint(triangulationRefImpl().tds().mirrorIndex(fh, index), true);

    fh = otherFace;
    index = otherIndex;
    fh->setConstraint(index, true);
    fh->neighbor(index)->setConstraint(triangulationRefImpl().tds().mirrorIndex(fh, index), true);

    if(encroachmentCriterion.isEncroached(constrainedTriangulation, startVertex, v))
      addEncroachedSubsegment(startVertex, v);

    if(encroachmentCriterion.isEncroached(constrainedTriangulation, endVertex, v))
      addEncroachedSubsegment(endVertex, v);
  } // end afterInsertionImpl

protected:
  /** \name Auxiliary functions */

  void setConstraintAtBothSides(const Edge& e, bool isConstrained)
  {
    const Edge mirror = triangulationRefImpl().mirrorEdge(e);
    e.first->setConstraint(e.second, isConstrained);
    mirror.first->setConstraint(mirror.second, isConstrained);
  }

  /** Add an edge `e` in the queue. */
  void addEncroachedSubsegment(const Edge& e)
  {
    const VertexHandle& va = e.first->vertex(constrainedTriangulation. cw(e.second));
    const VertexHandle& vb = e.first->vertex(constrainedTriangulation.ccw(e.second));
    this->addBadElement(ConstrainedEdge(va, vb)); // see the Container
  }

  /** Add an edge `(va, vb)` in the queue. */
  void addEncroachedSubsegment(const VertexHandle& va,
                               const VertexHandle& vb)
  {
    this->addBadElement(ConstrainedEdge(va, vb)); // see the Container
  }

}; // end class _EncroachedSubsegmentsLevelBase

/**
 * The mesher level of the edges. It is the one with the highest priority, so its previous level is
 * the null one (section [RINE2007].3.2).
 */
template <typename Tr, typename Self>
struct _EncroachedSubsegmentsLevelTypes
{
  typedef _TriangulationMesherLevelTraits2<Tr> TriangulationTraits;

  typedef _MesherLevel <
    Tr,
    Self,
    typename Tr::Edge,
    _NullMesherLevel,
    TriangulationTraits> EdgesMesherLevel;
}; // end _EncroachedSubsegmentsLevelTypes

#endif // CGAL_ENCROACHED_SUBSEGMENTS_LEVEL_BASE_H
