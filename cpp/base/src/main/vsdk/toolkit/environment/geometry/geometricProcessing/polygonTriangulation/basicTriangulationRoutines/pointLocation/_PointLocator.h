// Copyright (c) 1997-2010  INRIA Sophia-Antipolis (France).
// All rights reserved.
//
// This file is part of CGAL (www.cgal.org).
//
// $URL$
// $Id$
// SPDX-License-Identifier: GPL-3.0-or-later OR LicenseRef-Commercial
//
// Author(s)     : Olivier Devillers, Mariette Yvinec

// References:
// [BOIS2002] Boissonnat, J.-D. et al. "Triangulations in CGAL". Computational
//     Geometry 22(1-3), 2002, pp. 5-19.
// [DEVI2002] Devillers, O., Pion, S. and Teillaud, M. "Walking in a
//     Triangulation". International Journal of Foundations of Computer Science
//     13(2), 2002, pp. 181-199.
// [FUNK2005] Funke, S., Mehlhorn, K. and Naher, S. "Structural filtering: a
//     paradigm for efficient and exact geometric programs". Computational
//     Geometry 31(3), 2005, pp. 179-194.
// [LAWS1977] Lawson, C. L. "Software for C1 Surface Interpolation". JPL
//     Publication 77-30, 1977. Also in Mathematical Software III, Academic
//     Press, 1977, pp. 161-194.

#ifndef CGAL_POINT_LOCATOR_H
#define CGAL_POINT_LOCATOR_H

#include "java/util/Random.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/planar/_PlanarConstructions.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/constrainedDelaunay/_Sign.h"

/**
 * Point location in a triangulation: finds the face, the edge or the vertex where a point is. It
 * does not have any search structure besides the triangulation itself, where it walks from face to
 * face, as described in [DEVI2002]. The steps are the ones of section [FUNK2005].2: see `locate`.
 *
 * Correspondence with the articles:
 * - stochastic walk, section [DEVI2002].5.1: `walkIn2D`, with exact predicates.
 * - remembering visibility walk, section [DEVI2002].5.1: `inexactLocate`, with cheap ones.
 * - structural filtering, section [FUNK2005].4.2: `locate`, that joins both of them.
 *
 * \param Tr is the type of the triangulation.
 */
template <class Tr>
class _PointLocator
{
  typedef typename Tr::Point Point;
  typedef typename Tr::VertexHandle VertexHandle;
  typedef typename Tr::FaceHandle FaceHandle;
  typedef typename Tr::LocateType LocateType;
  typedef typename Tr::FiniteEdgesIterator FiniteEdgesIterator;

  // For the walk with cheap predicates, that may cycle.
  static constexpr int MAXIMUM_STEPS = 2500;

  const Tr& triangulation;

public:
  explicit _PointLocator(const Tr& triangulation) : triangulation(triangulation) {}

  /**
   * Point location with structural filtering, as described in section [FUNK2005].2 and, for
   * Delaunay triangulations, in section [FUNK2005].4.2. It is a search step: it does not change the
   * triangulation, so its predicates may err as long as the final answer is right. It has two
   * parts:
   * - `inexactLocate` searches with the "cheap" predicates, that are evaluated with floating point
   *   arithmetic and without a bound of the error.
   * - `exactLocate` checks the answer with the "expensive" predicates, that are always right. It
   *   is done with the orientations of the point with respect to the three sides of the triangle.
   *   When one of them fails, the repair is to walk across that side, until the right triangle is
   *   reached.
   *
   * The update steps, that are the insertions and the flips, only use exact predicates, so an error
   * of the search never damages the triangulation.
   */
  FaceHandle
  locate(const Point& p, LocateType& lt, int& li, FaceHandle start) const
  {
    return exactLocate(p, lt, li, inexactLocate(p, start, MAXIMUM_STEPS));
  }

private:
  FaceHandle exactLocate(const Point& p, LocateType& lt, int& li, FaceHandle start) const;
  FaceHandle inexactLocate(const Point& t, FaceHandle start, int remainingSteps) const;
  FaceHandle locateIn1D(const Point& t, LocateType& lt, int& li) const;
  FaceHandle walkIn2D(FaceHandle c, const Point& t, LocateType& lt, int& li) const;
  bool hasInexactNegativeOrientation(const Point& p, const Point& q, const Point& r) const;
};

/**
 * Point location for any dimension of the triangulation. In two dimensions, it is the walk with
 * exact predicates, that is the check and the repair of section [FUNK2005].4.2 when it starts at
 * the answer of `inexactLocate`.
 */
template <class Tr>
typename _PointLocator<Tr>::FaceHandle
_PointLocator<Tr>::
exactLocate(const Point& p,
            LocateType& lt,
            int& li,
            FaceHandle start) const
{
  li = 4; //general init to avoid warnings.
  lt = Tr::OUTSIDE_AFFINE_HULL; //same
  if (triangulation.dimension() < 0) {
    return FaceHandle();
  }
  if( triangulation.dimension() == 0) {
    // Do not use finiteVertex directly because there can be hidden vertices
    // (regular triangulations)
    if (triangulation.xyEqual(p,triangulation.finiteVertex()->face()->vertex(0)->point())){
      lt = Tr::VERTEX ;
    }
    return FaceHandle();
  }
  if(triangulation.dimension() == 1){
    return locateIn1D(p, lt, li);
  }

  if(start == FaceHandle()) {
    start = triangulation.infiniteFace()->
            neighbor(triangulation.infiniteFace()->index(triangulation.infiniteVertex()));
  } else if(triangulation.isInfinite(start)) {
    start = start->neighbor(start->index(triangulation.infiniteVertex()));
  }

  return walkIn2D(start, p, lt, li);
}

/**
 * Walk with approximate orientations, to find a face that is close to the point: `walkIn2D`
 * starts from it, so almost all of the steps are cheap and the answer is still exact. It is the
 * search with cheap predicates of the structural filtering, from sections [FUNK2005].2 and
 * [FUNK2005].4.2 (see `locate`). An error may be harmless, because there are several paths to the
 * right triangle (figure [FUNK2005].1).
 *
 * With respect to the article, the search structure is another one. Section [FUNK2005].4.2 goes
 * down the history graph of the insertions, that is acyclic, so the search always ends even if the
 * predicates err. Here there is no history, and the search is a walk in the triangulation itself:
 * the remembering visibility walk of section [DEVI2002].5.1, without the randomness of the
 * stochastic one. It may cycle, because of the errors or because the triangulation is not Delaunay,
 * so the number of its steps is limited to `remainingSteps`. Any face is a valid answer.
 */
template <class Tr>
inline
typename _PointLocator<Tr>::FaceHandle
_PointLocator<Tr>::
inexactLocate(const Point & t, FaceHandle start, int remainingSteps) const
{
  if(triangulation.dimension() < 2) return start;

  if(start == FaceHandle()){
    start = triangulation.infiniteFace()->
      neighbor(triangulation.infiniteFace()->index(triangulation.infiniteVertex()));
  } else if(triangulation.isInfinite(start)){
    start = start->neighbor(start->index(triangulation.infiniteVertex()));
  }

  FaceHandle previous = FaceHandle(), c = start;
  bool first = true;
  while (1) {
    if(!(remainingSteps--)) return c;

    if ( triangulation.isInfinite(c) ) return c;

    const Point & p0 = c->vertex( 0 )->point();
    const Point & p1 = c->vertex( 1 )->point();
    const Point & p2 = c->vertex( 2 )->point();

    if(first) {
      previous = c;
      first = false;
      if(hasInexactNegativeOrientation(p0,p1,t) ) {
        c = c->neighbor( 2 );
        continue;
      }
      if(hasInexactNegativeOrientation(p1,p2,t) ) {
        c = c->neighbor( 0 );
        continue;
      }
      if (hasInexactNegativeOrientation(p2,p0,t) ) {
        c = c->neighbor( 1 );
        continue;
      }
    } else {
      if(c->neighbor(0) == previous){
        previous = c;
        if (hasInexactNegativeOrientation(p0,p1,t) ) {
          c = c->neighbor( 2 );
          continue;
        }
        if (hasInexactNegativeOrientation(p2,p0,t) ) {
          c = c->neighbor( 1 );
          continue;
        }
      } else if(c->neighbor(1) == previous){
        previous = c;
        if (hasInexactNegativeOrientation(p0,p1,t) ) {
          c = c->neighbor( 2 );
          continue;
        }
        if (hasInexactNegativeOrientation(p1,p2,t) ) {
          c = c->neighbor( 0 );
          continue;
        }
      } else {
        previous = c;
        if (hasInexactNegativeOrientation(p2,p0,t) ) {
          c = c->neighbor( 1 );
          continue;
        }
        if (hasInexactNegativeOrientation(p1,p2,t) ) {
          c = c->neighbor( 0 );
          continue;
        }
      }
    }
    break;
  }
  return c;
}

/**
 * The "cheap" evaluation of the orientation, from section [FUNK2005].2: only the first of the three
 * stages of a filtered predicate, that is the sign of the floating point result. The "expensive"
 * one is `orientation`, that also bounds the error, and repeats the computation when it has to.
 */
template <class Tr>
inline
bool
_PointLocator<Tr>::
hasInexactNegativeOrientation(const Point &p, const Point &q,
                              const Point &r) const
{
  return _PlanarConstructions::determinant(q.x - p.x, q.y - p.y, r.x - p.x, r.y - p.y) < 0;
}

/** Point location among collinear points: the edges are visited one by one. */
template <class Tr>
typename _PointLocator<Tr>::FaceHandle
_PointLocator<Tr>::
locateIn1D(const Point& t,
           LocateType& lt,
           int& li) const
{
  FaceHandle ff = triangulation.infiniteFace();
  int iv = ff->index(triangulation.infiniteVertex());
  FaceHandle f = ff->neighbor(iv);
  _Orientation pqt = triangulation.orientation(f->vertex(0)->point(),
                                f->vertex(1)->point(),
                                t);
  if(pqt == RIGHT_TURN || pqt == LEFT_TURN) {
    lt = Tr::OUTSIDE_AFFINE_HULL;
    li = 4 ;// should not be used
    return FaceHandle();
  }

  int i= f->index(ff);
  if (triangulation.collinearBetween(t,f->vertex(1-i)->point(),f->vertex(i)->point())) {
    lt = Tr::OUTSIDE_CONVEX_HULL;
    li = iv;
    return ff;
  }

  if( triangulation.xyEqual(t,f->vertex(1-i)->point()) ){
    lt = Tr::VERTEX;
    li=1-i;
    return f;
  }

  ff = ff->neighbor(1-iv); //the other infinite face
  iv = ff->index(triangulation.infiniteVertex());
  f = ff->neighbor(iv);
  i = f->index(ff);
  if (triangulation.collinearBetween(t,f->vertex(1-i)->point(),f->vertex(i)->point())) {
    lt = Tr::OUTSIDE_CONVEX_HULL;
    li = iv;
    return ff;
  }
  if( triangulation.xyEqual(t,f->vertex(1-i)->point()) ){
    lt = Tr::VERTEX;
    li=1-i;
    return f;
  }

  FiniteEdgesIterator eit= triangulation.finiteEdgesBegin();
  VertexHandle u,v;
  for( ; eit != triangulation.finiteEdgesEnd() ; eit++) {
    u = (*eit).first->vertex(0);
    v = (*eit).first->vertex(1);
    if(triangulation.xyEqual(t,v->point())){
      lt = Tr::VERTEX;
      li = 1;
      return (*eit).first;
    }
    if(triangulation.collinearBetween(u->point(), t, v->point())){
      lt = Tr::EDGE;
      li = 2;
      return (*eit).first;
    }
  }
  return FaceHandle();
}

/**
 * Walk from the face `c` to the one that contains `t`: the remembering stochastic walk of section
 * [DEVI2002].5.1, whose pseudo-code is in the appendix of the article. At each triangle, the walk
 * goes through an edge that separates it from `t`. The edge through which it arrived is not tested
 * ("remembering"), and the order of the others is random ("stochastic").
 *
 * `previous` is the variable of the same name in the pseudo-code, and `leftFirst` is its random
 * choice.
 *
 * The randomness is necessary: with a fixed order, as in section [LAWS1977].2.4, the walk may
 * cycle in a triangulation that is not Delaunay, as the constrained ones (figure [DEVI2002].5).
 * With it, theorem 2 of section [DEVI2002].5.2 proves that the walk ends with probability 1. The
 * degenerate cases, where `t` is on an edge or on a vertex, only matter in the last triangle.
 * Section [BOIS2002].5 also mentions this walk.
 *
 * Differences with the pseudo-code: the order in the first triangle is fixed; afterwards there are
 * only two edges to choose from, so a coin is enough; and the random sequence starts again in each
 * search, so the answer only depends on the triangulation, the start and the point.
 */
template <class Tr>
typename _PointLocator<Tr>::FaceHandle
_PointLocator<Tr>::
walkIn2D(FaceHandle c,
         const Point& t,
         LocateType& lt,
         int& li) const
{
  // Same sequence as boost::rand48, the generator of the original code: the
  // walk is always the same for the same triangulation and point.
  java::Random coin(((1LL << 16) | 0x330E) ^ 0x5DEECE66DLL);

  FaceHandle previous = FaceHandle();
  bool first = true;
  while (1) {
    if ( triangulation.isInfinite(c) ) {
      // c must contain t in its interior
      lt = Tr::OUTSIDE_CONVEX_HULL;
      li = c->index(triangulation.infiniteVertex());
      return c;
    }

    // else c is finite
    // Instead of testing its edges in a random order we do the following
    // until we find a neighbor to go further:
    // As we come from previous we do not have to check the edge leading to previous
    // Now we flip a coin in order to decide if we start checking the
    // edge before or the edge after the edge leading to previous
    // We do loop unrolling in order to find out if this is faster.
    // In the very beginning we do not have a previous, but for the first step
    // we do not need randomness
    int leftFirst = (static_cast<unsigned int>(coin.nextInt()) >> 1) & 1;

    const Point & p0 = c->vertex( 0 )->point();
    const Point & p1 = c->vertex( 1 )->point();
    const Point & p2 = c->vertex( 2 )->point();
    _Orientation o0, o1, o2;

    if(first){
      previous = c;
      first = false;
      o0 = triangulation.orientation(p0,p1,t);
      if ( o0 == NEGATIVE ) {
        c = c->neighbor( 2 );
        continue;
      }
      o1 = triangulation.orientation(p1,p2,t);
      if ( o1 == NEGATIVE ) {
        c = c->neighbor( 0 );
        continue;
      }
      o2 = triangulation.orientation(p2,p0,t);
      if ( o2 == NEGATIVE ) {
        c = c->neighbor( 1 );
        continue;
      }
    } else if(leftFirst){
      if(c->neighbor(0) == previous){
        previous = c;
        o0 = triangulation.orientation(p0,p1,t);
        if ( o0 == NEGATIVE ) {
          c = c->neighbor( 2 );
          continue;
        }
        o2 = triangulation.orientation(p2,p0,t);
        if ( o2 == NEGATIVE ) {
          c = c->neighbor( 1 );
          continue;
        }
        o1 = POSITIVE;
      } else if(c->neighbor(1) == previous){
        previous = c;
        o1 = triangulation.orientation(p1,p2,t);
        if ( o1 == NEGATIVE ) {
          c = c->neighbor( 0 );
          continue;
        }
        o0 = triangulation.orientation(p0,p1,t);
        if ( o0 == NEGATIVE ) {
          c = c->neighbor( 2 );
          continue;
        }
        o2 = POSITIVE;
      } else {
        previous = c;
        o2 = triangulation.orientation(p2,p0,t);
        if ( o2 == NEGATIVE ) {
          c = c->neighbor( 1 );
          continue;
        }
        o1 = triangulation.orientation(p1,p2,t);
        if ( o1 == NEGATIVE ) {
          c = c->neighbor( 0 );
          continue;
        }
        o0 = POSITIVE;
      }
    } else { // the right one first
      if(c->neighbor(0) == previous){
        previous = c;
        o2 = triangulation.orientation(p2,p0,t);
        if ( o2 == NEGATIVE ) {
          c = c->neighbor( 1 );
          continue;
        }
        o0 = triangulation.orientation(p0,p1,t);
        if ( o0 == NEGATIVE ) {
          c = c->neighbor( 2 );
          continue;
        }
        o1 = POSITIVE;
      } else if(c->neighbor(1) == previous){
        previous = c;
        o0 = triangulation.orientation(p0,p1,t);
        if ( o0 == NEGATIVE ) {
          c = c->neighbor( 2 );
          continue;
        }
        o1 = triangulation.orientation(p1,p2,t);
        if ( o1 == NEGATIVE ) {
          c = c->neighbor( 0 );
          continue;
        }
        o2 = POSITIVE;
      } else {
        previous = c;
        o1 = triangulation.orientation(p1,p2,t);
        if ( o1 == NEGATIVE ) {
          c = c->neighbor( 0 );
          continue;
        }
        o2 = triangulation.orientation(p2,p0,t);
        if ( o2 == NEGATIVE ) {
          c = c->neighbor( 1 );
          continue;
        }
        o0 = POSITIVE;
      }
    }

    // now p is in c or on its boundary
    int sum = ( o0 == COLLINEAR )
              + ( o1 == COLLINEAR )
              + ( o2 == COLLINEAR );
    switch (sum) {
      case 0:
      {
        lt = Tr::FACE;
        li = 4;
        break;
      }
      case 1:
      {
        lt = Tr::EDGE;
        li = ( o0 == COLLINEAR ) ? 2 :
                                   ( o1 == COLLINEAR ) ? 0 :
                                                         1;
        break;
      }
      case 2:
      {
        lt = Tr::VERTEX;
        li = ( o0 != COLLINEAR ) ? 2 :
                                   ( o1 != COLLINEAR ) ? 0 :
                                                         1;
        break;
      }
    }
    return c;
  }
}

#endif // CGAL_POINT_LOCATOR_H
