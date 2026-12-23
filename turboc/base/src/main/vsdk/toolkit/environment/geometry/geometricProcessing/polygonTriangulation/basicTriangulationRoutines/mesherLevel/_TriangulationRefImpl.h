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

#ifndef CGAL_TRIANGULATION_REF_IMPL_H
#define CGAL_TRIANGULATION_REF_IMPL_H

#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/_ConstrainedMesh.h"

/** This class implements the two `triangulationRefImpl` functions. */
class _TriangulationRefImpl
{
  _ConstrainedMesh& constrainedTriangulation;
public:
  _TriangulationRefImpl(_ConstrainedMesh& t) : constrainedTriangulation(t)
  {
  }

  _ConstrainedMesh& triangulationRefImpl()
  {
    return constrainedTriangulation;
  }
  const _ConstrainedMesh& triangulationRefImpl() const
  {
    return constrainedTriangulation;
  }
};

#endif // CGAL_TRIANGULATION_REF_IMPL_H
