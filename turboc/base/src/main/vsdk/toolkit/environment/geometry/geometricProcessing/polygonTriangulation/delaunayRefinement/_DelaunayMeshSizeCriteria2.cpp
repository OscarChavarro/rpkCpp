// Copyright (c) 2003-2004  INRIA Sophia-Antipolis (France).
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
// [SHEW2000] Shewchuk, J. R. "Mesh Generation for Domains with Small Angles".
//     Proc. 16th Annual Symposium on Computational Geometry, ACM, 2000, pp. 1-10.
// [SHEW2002] Shewchuk, J. R. "Delaunay Refinement Algorithms for Triangular
//     Mesh Generation". Computational Geometry 22(1-3), 2002, pp. 21-74.

#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/constrainedDelaunay/_DelaunayMeshVertexBase2.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/planar/_PlanarConstructions.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/delaunayRefinement/_DelaunayMeshSizeCriteria2.h"

BOOLEAN
_DelaunayMeshSizeCriteria2::Quality::
operator<(const Quality& q) const
{
  if( size() > 1 )
    if( q.size() > 1 )
      return ( size() > q.size() );
    else
      return TRUE; // *this is big but not q
  else
    if( q.size() >  1 )
      return FALSE; // q is big but not *this
  return( sine() < q.sine() );
}

_TriangleBadness
_DelaunayMeshSizeCriteria2::IsBad::
operator()(const Quality q) const
{
  if( q.size() > 1 )
    return OVERSIZED;
  if( q.sine() < minimumSquaredSine )
    return SKINNY;
  else
    return GOOD;
}

_TriangleBadness
_DelaunayMeshSizeCriteria2::IsBad::
operator()(_DelaunayMeshFaceBase2* fhRef,
           Quality& q) const
{
  const Point2& pa = fhRef->vertex(0)->point();
  const Point2& pb = fhRef->vertex(1)->point();
  const Point2& pc = fhRef->vertex(2)->point();

  double
    a = _PlanarConstructions::squaredDistance(pb, pc),
    b = _PlanarConstructions::squaredDistance(pc, pa),
    c = _PlanarConstructions::squaredDistance(pa, pb);

  double maximumSquaredLength; // squared max edge length
  double secondMaximumSquaredLength;

  if(a<b)
    {
      if(b<c) {
        maximumSquaredLength = c;
        secondMaximumSquaredLength = b;
      }
      else { // c<=b
        maximumSquaredLength = b;
        secondMaximumSquaredLength = ( a < c ? c : a );
      }
    }
  else // b<=a
    {
      if(a<c) {
        maximumSquaredLength = c;
        secondMaximumSquaredLength = a;
      }
      else { // c<=a
        maximumSquaredLength = a;
        secondMaximumSquaredLength = ( b < c ? c : b );
      }
    }

  q.setRelativeSize(0);
  if( squaredSizeBound != 0 )
    {
      q.setRelativeSize(maximumSquaredLength / squaredSizeBound);
        // normalized by size bound to deal
        // with size field
      if( q.size() > 1 )
        {
          q.setSquaredSine(1); // (do not compute sine)
          return OVERSIZED;
        }
    }

  double area = 2*_PlanarConstructions::signedArea(pa, pb, pc);

  q.setSquaredSine((area * area) / (maximumSquaredLength * secondMaximumSquaredLength)); // (sine)

  if( q.sine() < minimumSquaredSine )
    return SKINNY;
  else
    return GOOD;
}
