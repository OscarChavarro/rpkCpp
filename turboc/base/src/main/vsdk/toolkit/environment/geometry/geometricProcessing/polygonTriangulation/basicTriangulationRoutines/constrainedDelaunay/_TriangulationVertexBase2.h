// Copyright (c) 1997  INRIA Sophia-Antipolis (France).
// All rights reserved.
//
// This file is part of CGAL (www.cgal.org).
//
// $URL$
// $Id$
// SPDX-License-Identifier: GPL-3.0-or-later OR LicenseRef-Commercial
//
//
// Author(s)     : Mariette Yvinec

// References:
// [BOIS2002] Boissonnat, J.-D. et al. "Triangulations in CGAL". Computational
//     Geometry 22(1-3), 2002, pp. 5-19.

#ifndef CGAL_TRNG_VERTEX_BASE_2_H
#define CGAL_TRNG_VERTEX_BASE_2_H

#include "vsdk/toolkit/common/linealAlgebra/Vector2Dd.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/triangulationDataStructure/_TriangulationDsVertexBase2.h"

/**
 * Adds the position to the vertex. It is the geometric information of the bottom layer of section
 * [BOIS2002].4.2, that the data structure does not know.
 */
class _TriangulationVertexBase2
  : public _TriangulationDsVertexBase2

{
public:
  typedef Vector2Dd                            Point;

private:
  Point position;

public:
  _TriangulationVertexBase2 () : _TriangulationDsVertexBase2(), position() {}

  void setPoint(const Point & p) { position = p; }

  // the non const version of point() is undocument
  // but needed to make the point iterator works
  // using Lutz projection scheme
  Point&        point() { return position; }
};

#endif //CGAL_TRNG_VERTEX_BASE_2_H
