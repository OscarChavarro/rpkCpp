// Copyright (c) 2003-2006  INRIA Sophia-Antipolis (France).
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

#ifndef CGAL_DELAUNAY_MESH_CRITERIA_2_H
#define CGAL_DELAUNAY_MESH_CRITERIA_2_H

#include "vsdk/toolkit/common/linealAlgebra/Vector2Dd.h"

/**
 * Bound for the shape of the faces, as the squared sine of their smallest angle. It is 1 / (4 B^2)
 * for the bound B of the ratio of the circumradius to the shortest edge, from section [SHEW2000].4.
 */
class _DelaunayMeshCriteria2
{
  double minimumSquaredSine;

public:

  _DelaunayMeshCriteria2(const double squaredSine = 0.125)
    : minimumSquaredSine(squaredSine) {}

  inline
  double getMinimumSquaredSine() const { return minimumSquaredSine; }

  class IsBad
  {
  protected:
    const double minimumSquaredSine;
  public:
    typedef Vector2Dd Point2;

    IsBad(const double squaredSine)
      : minimumSquaredSine(squaredSine) {}
  };
};

#endif
