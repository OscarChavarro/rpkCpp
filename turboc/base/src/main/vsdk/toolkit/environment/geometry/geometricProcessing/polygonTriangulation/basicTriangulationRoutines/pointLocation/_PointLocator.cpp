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

#include "java/util/Random.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/constrainedDelaunay/_Sign.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/planar/_PlanarConstructions.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/pointLocation/_PointLocator.h"

/**
 * Point location for any dimension of the triangulation. In two dimensions, it is the walk with
 * exact predicates, that is the check and the repair of section [FUNK2005].4.2 when it starts at
 * the answer of `inexactLocate`.
 */
_PointLocator::FaceHandle
_PointLocator::
exactLocate(const Point& p,
            LocateType& lt,
            int& li,
            FaceHandle startRef) const
{
  li = 4; //general init to avoid warnings.
  lt = _Triangulation2::OUTSIDE_AFFINE_HULL; //same
  if (triangulation.dimension() < 0) {
    return (FaceHandle)NULL;
  }
  if( triangulation.dimension() == 0) {
    // Do not use finiteVertex directly because there can be hidden vertices
    // (regular triangulations)
    if (triangulation.xyEqual(p,triangulation.finiteVertex()->face()->vertex(0)->point())){
      lt = _Triangulation2::VERTEX ;
    }
    return (FaceHandle)NULL;
  }
  if(triangulation.dimension() == 1){
    return locateIn1D(p, lt, li);
  }

  if(startRef == NULL) {
    startRef = triangulation.infiniteFace()->
            neighbor(triangulation.infiniteFace()->index(triangulation.infiniteVertex()));
  } else if(triangulation.isInfinite(startRef)) {
    startRef = startRef->neighbor(startRef->index(triangulation.infiniteVertex()));
  }

  return walkIn2D(startRef, p, lt, li);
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
_PointLocator::FaceHandle
_PointLocator::
inexactLocate(const Point & t, FaceHandle startRef, int remainingSteps) const
{
  if(triangulation.dimension() < 2) return startRef;

  if(startRef == NULL){
    startRef = triangulation.infiniteFace()->
      neighbor(triangulation.infiniteFace()->index(triangulation.infiniteVertex()));
  } else if(triangulation.isInfinite(startRef)){
    startRef = startRef->neighbor(startRef->index(triangulation.infiniteVertex()));
  }

  /// ARENA: `previousRef`, `cRef`: face of the `_CompactContainer` of the triangulation; valid
  /// until it is erased.
  FaceHandle previousRef = NULL, cRef = startRef;
  BOOLEAN first = TRUE;
  while (1) {
    if(!(remainingSteps--)) return cRef;

    if ( triangulation.isInfinite(cRef) ) return cRef;

    const Point & p0 = cRef->vertex( 0 )->point();
    const Point & p1 = cRef->vertex( 1 )->point();
    const Point & p2 = cRef->vertex( 2 )->point();

    if(first) {
      previousRef = cRef;
      first = FALSE;
      if(hasInexactNegativeOrientation(p0,p1,t) ) {
        cRef = cRef->neighbor( 2 );
        continue;
      }
      if(hasInexactNegativeOrientation(p1,p2,t) ) {
        cRef = cRef->neighbor( 0 );
        continue;
      }
      if (hasInexactNegativeOrientation(p2,p0,t) ) {
        cRef = cRef->neighbor( 1 );
        continue;
      }
    } else {
      if(cRef->neighbor(0) == previousRef){
        previousRef = cRef;
        if (hasInexactNegativeOrientation(p0,p1,t) ) {
          cRef = cRef->neighbor( 2 );
          continue;
        }
        if (hasInexactNegativeOrientation(p2,p0,t) ) {
          cRef = cRef->neighbor( 1 );
          continue;
        }
      } else if(cRef->neighbor(1) == previousRef){
        previousRef = cRef;
        if (hasInexactNegativeOrientation(p0,p1,t) ) {
          cRef = cRef->neighbor( 2 );
          continue;
        }
        if (hasInexactNegativeOrientation(p1,p2,t) ) {
          cRef = cRef->neighbor( 0 );
          continue;
        }
      } else {
        previousRef = cRef;
        if (hasInexactNegativeOrientation(p2,p0,t) ) {
          cRef = cRef->neighbor( 1 );
          continue;
        }
        if (hasInexactNegativeOrientation(p1,p2,t) ) {
          cRef = cRef->neighbor( 0 );
          continue;
        }
      }
    }
    break;
  }
  return cRef;
}

/**
 * The "cheap" evaluation of the orientation, from section [FUNK2005].2: only the first of the three
 * stages of a filtered predicate, that is the sign of the floating point result. The "expensive"
 * one is `orientation`, that also bounds the error, and repeats the computation when it has to.
 */
BOOLEAN
_PointLocator::
hasInexactNegativeOrientation(const Point &p, const Point &q,
                              const Point &r) const
{
  return _PlanarConstructions::determinant(q.x() - p.x(), q.y() - p.y(), r.x() - p.x(), r.y() - p.y()) < 0;
}

/** Point location among collinear points: the edges are visited one by one. */
_PointLocator::FaceHandle
_PointLocator::
locateIn1D(const Point& t,
           LocateType& lt,
           int& li) const
{
  /// ARENA: face of the `_CompactContainer` of the triangulation; valid until it is erased.
  FaceHandle ffRef = triangulation.infiniteFace();
  int iv = ffRef->index(triangulation.infiniteVertex());
  /// ARENA: face of the `_CompactContainer` of the triangulation; valid until it is erased.
  FaceHandle fRef = ffRef->neighbor(iv);
  _Orientation pqt = triangulation.orientation(fRef->vertex(0)->point(),
                                fRef->vertex(1)->point(),
                                t);
  if(pqt == RIGHT_TURN || pqt == LEFT_TURN) {
    lt = _Triangulation2::OUTSIDE_AFFINE_HULL;
    li = 4 ;// should not be used
    return (FaceHandle)NULL;
  }

  int i= fRef->index(ffRef);
  if (triangulation.collinearBetween(t,fRef->vertex(1-i)->point(),fRef->vertex(i)->point())) {
    lt = _Triangulation2::OUTSIDE_CONVEX_HULL;
    li = iv;
    return ffRef;
  }

  if( triangulation.xyEqual(t,fRef->vertex(1-i)->point()) ){
    lt = _Triangulation2::VERTEX;
    li=1-i;
    return fRef;
  }

  ffRef = ffRef->neighbor(1-iv); //the other infinite face
  iv = ffRef->index(triangulation.infiniteVertex());
  fRef = ffRef->neighbor(iv);
  i = fRef->index(ffRef);
  if (triangulation.collinearBetween(t,fRef->vertex(1-i)->point(),fRef->vertex(i)->point())) {
    lt = _Triangulation2::OUTSIDE_CONVEX_HULL;
    li = iv;
    return ffRef;
  }
  if( triangulation.xyEqual(t,fRef->vertex(1-i)->point()) ){
    lt = _Triangulation2::VERTEX;
    li=1-i;
    return fRef;
  }

  FiniteEdgesIterator eit= triangulation.finiteEdgesBegin();
  /// ARENA: `uRef`, `vRef`: vertex of the `_CompactContainer` of the triangulation; valid until it
  /// is erased.
  VertexHandle uRef = NULL, vRef = NULL;
  for( ; eit != triangulation.finiteEdgesEnd() ; eit++) {
    uRef = (*eit).getFirst()->vertex(0);
    vRef = (*eit).getFirst()->vertex(1);
    if(triangulation.xyEqual(t,vRef->point())){
      lt = _Triangulation2::VERTEX;
      li = 1;
      return (*eit).getFirst();
    }
    if(triangulation.collinearBetween(uRef->point(), t, vRef->point())){
      lt = _Triangulation2::EDGE;
      li = 2;
      return (*eit).getFirst();
    }
  }
  return (FaceHandle)NULL;
}

/**
 * Walk from the face `cRef` to the one that contains `t`: the remembering stochastic walk of section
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
_PointLocator::FaceHandle
_PointLocator::
walkIn2D(FaceHandle cRef,
         const Point& t,
         LocateType& lt,
         int& li) const
{
  // Same sequence as boost::rand48, the generator of the original code: the
  // walk is always the same for the same triangulation and point.
  Random coin(((VSDK_LL(1) << 16) | 0x330EL) ^ VSDK_LL(0x5DEECE66D));

  /// ARENA: face of the `_CompactContainer` of the triangulation; valid until it is erased.
  FaceHandle previousRef = NULL;
  BOOLEAN first = TRUE;
  while (1) {
    if ( triangulation.isInfinite(cRef) ) {
      // c must contain t in its interior
      lt = _Triangulation2::OUTSIDE_CONVEX_HULL;
      li = cRef->index(triangulation.infiniteVertex());
      return cRef;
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
    int leftFirst = (((unsigned int)(coin.nextInt())) >> 1) & 1;

    const Point & p0 = cRef->vertex( 0 )->point();
    const Point & p1 = cRef->vertex( 1 )->point();
    const Point & p2 = cRef->vertex( 2 )->point();
    _Orientation o0, o1, o2;

    if(first){
      previousRef = cRef;
      first = FALSE;
      o0 = triangulation.orientation(p0,p1,t);
      if ( o0 == NEGATIVE ) {
        cRef = cRef->neighbor( 2 );
        continue;
      }
      o1 = triangulation.orientation(p1,p2,t);
      if ( o1 == NEGATIVE ) {
        cRef = cRef->neighbor( 0 );
        continue;
      }
      o2 = triangulation.orientation(p2,p0,t);
      if ( o2 == NEGATIVE ) {
        cRef = cRef->neighbor( 1 );
        continue;
      }
    } else if(leftFirst){
      if(cRef->neighbor(0) == previousRef){
        previousRef = cRef;
        o0 = triangulation.orientation(p0,p1,t);
        if ( o0 == NEGATIVE ) {
          cRef = cRef->neighbor( 2 );
          continue;
        }
        o2 = triangulation.orientation(p2,p0,t);
        if ( o2 == NEGATIVE ) {
          cRef = cRef->neighbor( 1 );
          continue;
        }
        o1 = POSITIVE;
      } else if(cRef->neighbor(1) == previousRef){
        previousRef = cRef;
        o1 = triangulation.orientation(p1,p2,t);
        if ( o1 == NEGATIVE ) {
          cRef = cRef->neighbor( 0 );
          continue;
        }
        o0 = triangulation.orientation(p0,p1,t);
        if ( o0 == NEGATIVE ) {
          cRef = cRef->neighbor( 2 );
          continue;
        }
        o2 = POSITIVE;
      } else {
        previousRef = cRef;
        o2 = triangulation.orientation(p2,p0,t);
        if ( o2 == NEGATIVE ) {
          cRef = cRef->neighbor( 1 );
          continue;
        }
        o1 = triangulation.orientation(p1,p2,t);
        if ( o1 == NEGATIVE ) {
          cRef = cRef->neighbor( 0 );
          continue;
        }
        o0 = POSITIVE;
      }
    } else { // the right one first
      if(cRef->neighbor(0) == previousRef){
        previousRef = cRef;
        o2 = triangulation.orientation(p2,p0,t);
        if ( o2 == NEGATIVE ) {
          cRef = cRef->neighbor( 1 );
          continue;
        }
        o0 = triangulation.orientation(p0,p1,t);
        if ( o0 == NEGATIVE ) {
          cRef = cRef->neighbor( 2 );
          continue;
        }
        o1 = POSITIVE;
      } else if(cRef->neighbor(1) == previousRef){
        previousRef = cRef;
        o0 = triangulation.orientation(p0,p1,t);
        if ( o0 == NEGATIVE ) {
          cRef = cRef->neighbor( 2 );
          continue;
        }
        o1 = triangulation.orientation(p1,p2,t);
        if ( o1 == NEGATIVE ) {
          cRef = cRef->neighbor( 0 );
          continue;
        }
        o2 = POSITIVE;
      } else {
        previousRef = cRef;
        o1 = triangulation.orientation(p1,p2,t);
        if ( o1 == NEGATIVE ) {
          cRef = cRef->neighbor( 0 );
          continue;
        }
        o2 = triangulation.orientation(p2,p0,t);
        if ( o2 == NEGATIVE ) {
          cRef = cRef->neighbor( 1 );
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
        lt = _Triangulation2::FACE;
        li = 4;
        break;
      }
      case 1:
      {
        lt = _Triangulation2::EDGE;
        li = ( o0 == COLLINEAR ) ? 2 :
                                   ( o1 == COLLINEAR ) ? 0 :
                                                         1;
        break;
      }
      case 2:
      {
        lt = _Triangulation2::VERTEX;
        li = ( o0 != COLLINEAR ) ? 2 :
                                   ( o1 != COLLINEAR ) ? 0 :
                                                         1;
        break;
      }
    }
    return cRef;
  }
}
