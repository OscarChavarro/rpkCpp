// Copyright (c) 2022  GeometryFactory (France).
// All rights reserved.
//
// This file is part of CGAL (www.cgal.org).
//
// $URL$
// $Id$
// SPDX-License-Identifier: GPL-3.0-or-later OR LicenseRef-Commercial
//
// Author(s)     : Andreas Fabri

#ifndef CGAL_MARK_DOMAIN_IN_TRNG_H
#define CGAL_MARK_DOMAIN_IN_TRNG_H

#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/constrainedDelaunay/_ConstrainedTriangulation2.h"

/**
 * Tells whether an edge separates the domain from the outside: in CGAL, every constrained edge.
 *
 * C++ port note: it is the template parameter `Border` of the cpp port, as a base class whose
 * `isBorder` the other predicates override.
 */
class _ConstrainedEdgeBorder
{
  const _ConstrainedTriangulation2& triangulation;

public:
  explicit _ConstrainedEdgeBorder(const _ConstrainedTriangulation2& constrainedTriangulation)
    : triangulation(constrainedTriangulation) {}
  virtual ~_ConstrainedEdgeBorder() {}

  virtual BOOLEAN isBorder(const _ConstrainedTriangulation2::Edge& e) const
  {
    return triangulation.isConstrained(e);
  }
};

//explore set of facets connected with non constrained edges,
//and attribute to each such set a nesting level.
//We start from facets incident to the infinite vertex, with a nesting
//level of 0. Then we recursively consider the non-explored facets incident
//to constrained edges bounding the former set and increase the nesting level by 1.
//Facets in the domain are those with an odd nesting level.
/**
 * Only the edges that `borders` tells are borders of the domain; `markDomainInTriangulation(cdt)`
 * takes every constrained edge, as CGAL does. The predicate is not in CGAL: the triangulators use
 * it when there are constrained edges inside of the domain.
 */
void
markDomainInTriangulation(_ConstrainedTriangulation2& cdt, const _ConstrainedEdgeBorder& borders);

void
markDomainInTriangulation(_ConstrainedTriangulation2& cdt);

#endif // CGAL_MARK_DOMAIN_IN_TRNG_H
