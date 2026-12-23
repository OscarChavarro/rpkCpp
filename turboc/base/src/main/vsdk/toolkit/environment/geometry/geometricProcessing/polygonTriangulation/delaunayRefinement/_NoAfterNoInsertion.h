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

#ifndef CGAL_NO_AFTER_NO_INSERTION_H
#define CGAL_NO_AFTER_NO_INSERTION_H

#include "vsdk/toolkit/common/linealAlgebra/Vector2Dd.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/mesherLevel/_TriangulationMesherLevelTraits2.h"

/** This class implements an empty afterNoInsertionImpl()
    function. */
class _NoAfterNoInsertion
{
public:
  void afterNoInsertionImpl(_DelaunayMeshFaceBase2* const&, const Vector2Dd&,
                            const _TriangulationMesherZone2& )
  {
  }
}; // end _NoAfterNoInsertion

#endif // CGAL_NO_AFTER_NO_INSERTION_H
