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
// Author(s)     : Jane Tournois

#ifndef CGAL_DELAUNAY_VERTEX_BASE_2_H
#define CGAL_DELAUNAY_VERTEX_BASE_2_H

#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/constrainedDelaunay/_TriangulationVertexBase2.h"

class _DelaunayMeshVertexBase2 : public _TriangulationVertexBase2
{
protected:
  double sizingInfo;

public:
  _DelaunayMeshVertexBase2()
    : _TriangulationVertexBase2()
    , sizingInfo(0.)
  {}

  void setSizingInfo(const double& s)
  {
    sizingInfo = s;
  }
  const double& getSizingInfo() const { return sizingInfo; }
};

#endif
