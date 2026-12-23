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

#ifndef CGAL_MESHER_LEVEL_DEFAULTS_H
#define CGAL_MESHER_LEVEL_DEFAULTS_H

#include "vsdk/toolkit/common/linealAlgebra/Vector2Dd.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/mesherLevel/_RefinementPointStatus.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/mesherLevel/_TriangulationMesherLevelTraits2.h"

/** This class implements an empty checkOwnRefinementPointImpl()
    function. The levels of a planar mesh do not reject their own points:
    only the ones of the levels with less priority are tested (section
    [RINE2007].3.1). */
class _NoOwnRefinementPointCheck
{
public:
  _RefinementPointStatus
  checkOwnRefinementPointImpl(const Vector2Dd&,
                              const _TriangulationMesherZone2&) const
  {
    return PERMITTED;
  }
}; // end _NoOwnRefinementPointCheck

#endif // CGAL_MESHER_LEVEL_DEFAULTS_H
