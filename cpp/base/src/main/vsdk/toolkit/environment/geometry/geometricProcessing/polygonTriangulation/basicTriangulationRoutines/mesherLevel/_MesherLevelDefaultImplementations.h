// Copyright (c) 2005  INRIA Sophia-Antipolis (France).
// All rights reserved.
//
// This file is part of CGAL (www.cgal.org)
//
// $URL$
// $Id$
// SPDX-License-Identifier: LGPL-3.0-or-later OR LicenseRef-Commercial
//
//
// Author(s)     : Laurent RINEAU

// References:
// [RINE2007] Rineau, L. and Yvinec, M. "A generic software design for Delaunay
//     refinement meshing". Computational Geometry 38(1-2), 2007, pp. 100-110.

#ifndef CGAL_MESHER_LEVEL_DEFAULT_IMPLEMENTATIONS_H
#define CGAL_MESHER_LEVEL_DEFAULT_IMPLEMENTATIONS_H

#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/mesherLevel/_MesherLevel.h"

/** This class implements the two `triangulationRefImpl` functions.
    \param Tr The triangulation type */
template <class Tr>
class _TriangulationRefImpl
{
  Tr& constrainedTriangulation;
public:
  _TriangulationRefImpl(Tr& t) : constrainedTriangulation(t)
  {
  }

  Tr& triangulationRefImpl()
  {
    return constrainedTriangulation;
  }
  const Tr& triangulationRefImpl() const
  {
    return constrainedTriangulation;
  }
}; // end class _TriangulationRefImpl<Tr>

/** This struct implements an empty checkOwnRefinementPointImpl()
    function. The levels of a planar mesh do not reject their own points:
    only the ones of the levels with less priority are tested (section
    [RINE2007].3.1). */
struct _NoOwnRefinementPointCheck
{
  template <typename Point, typename Zone>
  _RefinementPointStatus
  checkOwnRefinementPointImpl(const Point&, const Zone&) const
  {
    return PERMITTED;
  }
}; // end _NoOwnRefinementPointCheck

#endif // CGAL_MESHER_LEVEL_DEFAULT_IMPLEMENTATIONS_H
