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

#ifndef CGAL_DLN_MESH_SIZE_CRITERIA_2_H
#define CGAL_DLN_MESH_SIZE_CRITERIA_2_H

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector2Dd.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/constrainedDelaunay/_DelaunayMeshFaceBase2.h"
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
class _DelaunayMeshSizeCriteria2 :
    public _DelaunayMeshCriteria2
{
protected:
  double sizeBound; ///< For the length of the edges. There is not any if it is 0.

public:
  _DelaunayMeshSizeCriteria2(const double squaredSine = 0.125,
                             const double bound = 0)
    : _DelaunayMeshCriteria2(squaredSine), sizeBound(bound) {}

  inline
  double getSizeBound() const { return sizeBound; }

  /** Quality of a face, and priority of its division. */
  class Quality
  {
  private:
    double squaredSine;   // of the minimum angle
    double relativeSize;  // squared, 1 is the bound

  public:
    Quality() : squaredSine(0), relativeSize(0) {}

    double size() const { return relativeSize; }
    double sine() const { return squaredSine; }

    // As proposed in section [RUPP1995].6, the triangle with the smallest angle is the
    // first one to be split. Figure [SHEW2002].42 shows the importance of the order: 290
    // triangles, instead of 450 with a simple queue. The triangles that are too large go
    // before all the others, the largest one first, which is not in the articles.
    // q1<q2 means q1 is prioritized over q2
    // ( q1 == *this, q2 == q )
    BOOLEAN operator<(const Quality& q) const;

    double getSquaredSine() const { return squaredSine; }
    void setSquaredSine(double value) { squaredSine = value; }
    double getRelativeSize() const { return relativeSize; }
    void setRelativeSize(double value) { relativeSize = value; }
  };

  class IsBad: public _DelaunayMeshCriteria2::IsBad
  {
  protected:
    const double squaredSizeBound; // squared size bound on edge length
  public:
    typedef Vector2Dd Point2;

    IsBad(const double squaredSine,
          const double bound)
      : _DelaunayMeshCriteria2::IsBad(squaredSine),
        squaredSizeBound(bound * bound) {}

    _TriangleBadness operator()(const Quality q) const;

    /**
     * `squaredSine` is the one of the angle between the two longest edges, that is the smallest
     * one of the triangle.
     */
    /// ARENA: `fhRef`: face of the `_CompactContainer` of the triangulation; valid until it is
    /// erased.
    _TriangleBadness operator()(_DelaunayMeshFaceBase2* fhRef,
                                Quality& q) const;
  };

  IsBad isBadObject() const
  { return IsBad(getMinimumSquaredSine(), getSizeBound()); }
};

#endif
