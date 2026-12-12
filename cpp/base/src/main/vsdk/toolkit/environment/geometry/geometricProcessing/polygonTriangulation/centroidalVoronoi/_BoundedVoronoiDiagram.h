// Copyright (c) 2013 INRIA Sophia-Antipolis (France),
//               2014-2015 GeometryFactory (France).
// All rights reserved.
//
// This file is part of CGAL (www.cgal.org).
//
// $URL$
// $Id$
// SPDX-License-Identifier: GPL-3.0-or-later OR LicenseRef-Commercial
//
// Author(s) : Jane Tournois, Raul Gallegos, Pierre Alliez
//

// References:
// [TOUR2010b] Tournois, J., Alliez, P. and Devillers, O. "2D Centroidal Voronoi
//     Tessellations with Constraints". Numerical Mathematics: Theory, Methods
//     and Applications 3(2), 2010, pp. 212-222.

#ifndef CGAL_BOUNDED_VORONOI_DIAGRAM_H
#define CGAL_BOUNDED_VORONOI_DIAGRAM_H

#include "java/util/ArrayDeque.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/planar/_PlanarConstructions.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/planar/_PlanarPredicates.h"

/**
 * Bounded Voronoi diagram of a constrained Delaunay triangulation, as described in section
 * [TOUR2010b].2. The cell of a vertex has the points that are closer to it than to any other
 * vertex, where the distance is infinite when a constrained edge hides the point. The cells are
 * the ones of the ordinary diagram, clipped by the constrained edges, so they are convex and
 * simply connected, as the Lloyd iteration needs.
 *
 * It is the pseudo-dual of the triangulation: the vertex of the diagram that corresponds to a
 * triangle is its circumcenter, unless the triangle is blind. From definition [TOUR2010b].2.1, a
 * triangle is blind when a constrained edge separates it from its circumcenter. See figures
 * [TOUR2010b].4 and [TOUR2010b].5.
 *
 * Correspondence with [TOUR2010b]:
 * - algorithm [TOUR2010b].1, "Tag blind triangles": `tagFacesBlind`, with its inner loops in
 *   `tagNeighborsBlind` and `pushUnvisitedNeighbors`.
 * - predicate P of section [TOUR2010b].2: `segmentHidesCircumcenter`.
 * - algorithm [TOUR2010b].2, "Construct a BVD cell": `boundedCell`.
 * - not in the article: the test of flat triangles, and the cells that are not bounded, which
 *   are returned empty.
 *
 * Cdt should be of the type _ConstrainedDelaunayTriangulation2
 * and the face base should be _ConstrainedDelaunayTriangulationFaceBase2
 */
template <class Cdt>
class _BoundedVoronoiDiagram
{
public:
  // typedefs for basic primitives
  typedef typename Cdt::VertexHandle          VertexHandle;
  typedef typename Cdt::FaceHandle            FaceHandle;
  typedef typename Cdt::Edge                   Edge;
  typedef typename Cdt::AllFacesIterator     AllFacesIterator;
  typedef typename Cdt::FiniteEdgesIterator  FiniteEdgesIterator;
  typedef typename Cdt::FaceCirculator        FaceCirculator;

  typedef typename Cdt::Point                 Point;

protected:
  const Cdt& cdt;

public:
  _BoundedVoronoiDiagram(const Cdt& cdt)
    : cdt(cdt)
  {
  }

  //----------------------------------------------------------------
  //--------------------ABOUT FACES SIGHT---------------------------
  //----------------------------------------------------------------

public:
  /**
   * First step of algorithm [TOUR2010b].1, "Tag all triangles non-blind by default".
   * blind = false IFF each face sees its circumcenter
   */
  void tagAllFacesBlind(const bool blind)
  {
    for(AllFacesIterator f = cdt.allFacesBegin();
         f != cdt.allFacesEnd();
         ++f)
      f->setBlind(blind);
  }

  /**
   * Finds the blind triangles, and the constrained edge that blinds each of them, following
   * algorithm [TOUR2010b].1. Only the constrained edges are visited, because the triangles that
   * an edge blinds are a connected component that is incident to it (section [TOUR2010b].2).
   * The two calls of the loop are the ones "for both adjacent triangles f_e to e" of the
   * algorithm.
   */
  void tagFacesBlind()
  {
    if(cdt.dimension() < 2)
      return;

    tagAllFacesBlind(false);

    // for each constrained edge, mark blinded triangles
    for(FiniteEdgesIterator e = cdt.finiteEdgesBegin();
         e != cdt.finiteEdgesEnd();
         ++e)
    {
      Edge edge = *e;
      if(cdt.isConstrained(edge))
      {
        tagNeighborsBlind(edge);
        tagNeighborsBlind(cdt.mirrorEdge(edge));
      }
    }
  }

private:
  /**
   * Innermost step of algorithm [TOUR2010b].1, "if f is blinded by e (use P) then tag f as
   * blinded by e".
   */
  void tagFaceBlind(FaceHandle& f, const Edge& constraint)
  {
    if(segmentHidesCircumcenter(cdt.segment(constraint),
                                cdt.triangle(f)))
    {
      f->setBlind(true);
      f->setBlindingConstraint(constraint);
    }
  }

  /**
   * Predicate P from section [TOUR2010b].2, in the opposite sense: returns true if the triangle
   * tr and its circumcenter are on the opposite side of the segment seg. As in the article, the
   * circumcenter is never constructed. A circumcenter that is on the line of the segment is
   * hidden too.
   */
  bool segmentHidesCircumcenter(const _PlanarSegment& seg,
                                const _PlanarTriangle& tr)
  {
    return _PlanarPredicates::sideOfCircumcenter(seg, tr) <= 0;
  }

  /**
   * Tags the triangles that are blinded by the constraint, at the side of its face: a traversal
   * from that face, with a stack. It follows the loop "while triangles is non-empty" of algorithm
   * [TOUR2010b].1, where `seed` is f_e, `constraint` is e and `faces` is the stack "triangles".
   * With respect to the original algorithm, current implementation adds an extra check: the flat
   * triangles do not start a traversal.
   */
  void tagNeighborsBlind(const Edge& constraint)
  {
    FaceHandle seed = constraint.first;

    if(!cdt.isInfinite(seed)
       && !seed->isBlind()
       && cdt.orientation(seed->vertex(0)->point(),
                          seed->vertex(1)->point(),
                          seed->vertex(2)->point()) != COLLINEAR )
       //to avoid flat triangles outside the domain
    {
      java::ArrayDeque<FaceHandle> faces;
      faces.push(seed);

      while(!faces.isEmpty())
      {
        FaceHandle f = faces.pop();
        this->tagFaceBlind(f, constraint);
        if(f->isBlind())
          this->pushUnvisitedNeighbors(f, faces);
      }
    }
  }

  /**
   * Last loop of algorithm [TOUR2010b].1: puts in the stack the neighbors f' of f that are
   * finite, are not tagged as blind, and share with f an edge that is not constrained.
   */
  void pushUnvisitedNeighbors(const FaceHandle& f,
                              java::ArrayDeque<FaceHandle>& faces) const
  {
    for(int i=0; i<3; ++i)
    {
      FaceHandle fi = f->neighbor(i);
      Edge edgeI = Edge(f, i);
      if(!cdt.isConstrained(edgeI) &&
          !fi->isBlind() &&
          !cdt.isInfinite(fi))
        faces.push(fi);
    }
  }

  /*--------------------------------------------------------------
  ---------------------- BVD CONSTRUCTION ------------------------
  --------------------------------------------------------------*/

public:
  /**
   * Vertices of the cell of v, in counterclockwise order, following algorithm [TOUR2010b].2:
   * a turn around the vertex that adds circumcenters, or intersections of the edges of the
   * ordinary diagram with the constrained edges (figure [TOUR2010b].5).
   *
   * Variables follow the ones of the algorithm: `polygon` is P, `face` is f, `next` is f_next,
   * `line` is L_(f,f_next), and the results of `getBlindingConstraint` are S_f and S_f_next. The
   * order of the cases is the same.
   *
   * There are two differences. The same constraint can be stored from each one of its two
   * faces, so S_f is also compared with the mirror edge of S_f_next. There are not any vertices
   * for the cells that are not bounded, which the article does not mention: it only builds the
   * cells of the vertices without constraints, that are the ones that the Lloyd iteration moves.
   */
  java::ArrayList<Point> boundedCell(VertexHandle v) const
  {
    java::ArrayList<Point> polygon;
    if(isCellUnbounded(v))
      return polygon;

    FaceCirculator face = cdt.incidentFaces(v);
    FaceCirculator end = face;
    FaceCirculator next = face;

    do
    {
      next++;
      const _PlanarLine line(cdt.circumcenter(face), cdt.circumcenter(next));

      if(!face->isBlind()) //face sees
      {
        polygon.add(cdt.circumcenter(face));
        if(next->isBlind())  //next doesn't
        {
          polygon.add(intersect(line, next->getBlindingConstraint()));
        }
      }
      else //face doesn't see
      {
        if(!next->isBlind()) //next sees
        {
          polygon.add(intersect(line, face->getBlindingConstraint()));
        }
        else //next doesn't
        {
          if(face->getBlindingConstraint() != next->getBlindingConstraint()
            && face->getBlindingConstraint() != cdt.mirrorEdge(next->getBlindingConstraint()))
            // the 2 blinding_constraints are different
          {
            polygon.add(intersect(line, face->getBlindingConstraint()));

            polygon.add(intersect(line, next->getBlindingConstraint()));
          }
        }
      }
    } while(++face != end);

    return polygon;
  }

private:
  /** Point L_(f,f_next) ∩ S of algorithm [TOUR2010b].2. */
  Point intersect(const _PlanarLine& line, const Edge& constraint) const
  {
    const _PlanarSegment segment = cdt.segment(constraint);
    Point point;
    _PlanarConstructions::intersect(line, _PlanarLine(segment.source, segment.target), point);
    return point;
  }

  /** Returns true iff the generator's cell is on the convex hull. */
  bool isCellUnbounded(const VertexHandle generator) const
  {
    FaceCirculator face = cdt.incidentFaces(generator);
    FaceCirculator begin = face;
    do {
      if(cdt.isInfinite(face))
        return true;
    } while(++face != begin);
    return false;
  }
};// class ConstrainedVoronoiDiagram

#endif // CGAL_BOUNDED_VORONOI_DIAGRAM_H
