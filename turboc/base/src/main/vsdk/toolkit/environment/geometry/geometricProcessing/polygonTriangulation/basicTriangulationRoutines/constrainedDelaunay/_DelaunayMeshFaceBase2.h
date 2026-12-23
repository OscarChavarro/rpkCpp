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

#ifndef CGAL_DELAUNAY_FACE_BASE_2_H
#define CGAL_DELAUNAY_FACE_BASE_2_H

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/constrainedDelaunay/_ConstrainedDelaunayTriangulationFaceBase2.h"

class _DelaunayMeshFaceBase2 : public _ConstrainedDelaunayTriangulationFaceBase2
{
protected:
  BOOLEAN inDomain;

public:
  _DelaunayMeshFaceBase2(): _ConstrainedDelaunayTriangulationFaceBase2(), inDomain(FALSE) {}

  _DelaunayMeshFaceBase2(VertexHandle v0,
                         VertexHandle v1,
                         VertexHandle v2)
    : _ConstrainedDelaunayTriangulationFaceBase2(v0,v1,v2), inDomain(FALSE) {}

  _DelaunayMeshFaceBase2(VertexHandle v0,
                         VertexHandle v1,
                         VertexHandle v2,
                         FaceHandle n0,
                         FaceHandle n1,
                         FaceHandle n2)
    : _ConstrainedDelaunayTriangulationFaceBase2(v0,v1,v2,n0,n1,n2), inDomain(FALSE) {}

  inline
  BOOLEAN isInDomain() const { return inDomain; }

  inline
  void setInDomain(const BOOLEAN b) { inDomain=b; }
};

#endif
