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

#ifndef CGAL_DELAUNAY_MESH_SIZE_CRITERIA_2_H
#define CGAL_DELAUNAY_MESH_SIZE_CRITERIA_2_H

#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/planar/_PlanarConstructions.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/delaunayRefinement/_TriangleBadness.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/delaunayRefinement/_DelaunayMeshCriteria2.h"

/**
 * Criteria for the faces: a bound for the smallest angle, and a bound for the length of the edges.
 *
 * Section [SHEW2000].4 measures the quality of a triangle with the ratio of its circumradius to its
 * shortest edge, that is 1 / (2 sin(angle)) for its smallest angle. From theorem 2 of that section,
 * the refinement ends when the bound B of the ratio is at least sqrt(2), if the segments of the
 * input form angles of at least 60 degrees. The bound is given here as the squared sine of the
 * angle, that is 1 / (4 B^2). Its default value is the one for B = sqrt(2): 0.125, that is 20.7
 * degrees.
 *
 * The bound for the size is proposed in section [RUPP1995].6, for the circumradius. Here it is for
 * the longest edge.
 */
template <class CDT>
class _DelaunayMeshSizeCriteria2 :
    public virtual _DelaunayMeshCriteria2<CDT>
{
protected:
  double sizeBound; ///< For the length of the edges. There is not any if it is 0.

public:
  typedef _DelaunayMeshCriteria2<CDT> Base;

  _DelaunayMeshSizeCriteria2(const double minimumSquaredSine = 0.125,
                             const double sizeBound = 0)
    : Base(minimumSquaredSine), sizeBound(sizeBound) {}

  inline
  double getSizeBound() const { return sizeBound; }

  /** Quality of a face, and priority of its division. */
  class Quality
  {
  public:
    double squaredSine;   // of the minimum angle
    double relativeSize;  // squared, 1 is the bound

    Quality() : squaredSine(0), relativeSize(0) {}

    double size() const { return relativeSize; }
    double sine() const { return squaredSine; }

    // As proposed in section [RUPP1995].6, the triangle with the smallest angle is the
    // first one to be split. Figure [SHEW2002].42 shows the importance of the order: 290
    // triangles, instead of 450 with a simple queue. The triangles that are too large go
    // before all the others, the largest one first, which is not in the articles.
    // q1<q2 means q1 is prioritized over q2
    // ( q1 == *this, q2 == q )
    bool operator<(const Quality& q) const
    {
      if( size() > 1 )
        if( q.size() > 1 )
          return ( size() > q.size() );
        else
          return true; // *this is big but not q
      else
        if( q.size() >  1 )
          return false; // q is big but not *this
      return( sine() < q.sine() );
    }
  };

  class IsBad: public Base::IsBad
  {
  protected:
    const double squaredSizeBound; // squared size bound on edge length
  public:
    typedef typename Base::IsBad::Point2 Point2;

    IsBad(const double minimumSquaredSine,
          const double sizeBound)
      : Base::IsBad(minimumSquaredSine),
        squaredSizeBound(sizeBound * sizeBound) {}

    _TriangleBadness operator()(const Quality q) const
    {
      if( q.size() > 1 )
        return OVERSIZED;
      if( q.sine() < this->minimumSquaredSine )
        return SKINNY;
      else
        return GOOD;
    }

    /**
     * `squaredSine` is the one of the angle between the two longest edges, that is the smallest
     * one of the triangle.
     */
    _TriangleBadness operator()(const typename CDT::FaceHandle& fh,
                                Quality& q) const
    {
      const Point2& pa = fh->vertex(0)->point();
      const Point2& pb = fh->vertex(1)->point();
      const Point2& pc = fh->vertex(2)->point();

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

      q.relativeSize = 0;
      if( squaredSizeBound != 0 )
        {
          q.relativeSize = maximumSquaredLength / squaredSizeBound;
            // normalized by size bound to deal
            // with size field
          if( q.size() > 1 )
            {
              q.squaredSine = 1; // (do not compute sine)
              return OVERSIZED;
            }
        }

      double area = 2*_PlanarConstructions::signedArea(pa, pb, pc);

      q.squaredSine = (area * area) / (maximumSquaredLength * secondMaximumSquaredLength); // (sine)

      if( q.sine() < this->minimumSquaredSine )
        return SKINNY;
      else
        return GOOD;
    }
  };

  IsBad isBadObject() const
  { return IsBad(this->getMinimumSquaredSine(), getSizeBound()); }
};

#endif
