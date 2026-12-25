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

  /// ARENA: `v0Ref`, `v1Ref`, `v2Ref`: vertex of the `_CompactContainer` of the triangulation;
  /// valid until it is erased.
  _DelaunayMeshFaceBase2(VertexHandle v0Ref,
                         VertexHandle v1Ref,
                         VertexHandle v2Ref)
    : _ConstrainedDelaunayTriangulationFaceBase2(v0Ref,v1Ref,v2Ref), inDomain(FALSE) {}

  /// ARENA: `v0Ref`, `v1Ref`, `v2Ref`: vertex of the `_CompactContainer` of the triangulation;
  /// valid until it is erased.
  /// ARENA: `n0Ref`, `n1Ref`, `n2Ref`: face of the `_CompactContainer` of the triangulation; valid
  /// until it is erased.
  _DelaunayMeshFaceBase2(VertexHandle v0Ref,
                         VertexHandle v1Ref,
                         VertexHandle v2Ref,
                         FaceHandle n0Ref,
                         FaceHandle n1Ref,
                         FaceHandle n2Ref)
    : _ConstrainedDelaunayTriangulationFaceBase2(v0Ref,v1Ref,v2Ref,n0Ref,n1Ref,n2Ref), inDomain(FALSE) {}

  inline
  BOOLEAN isInDomain() const { return inDomain; }

  inline
  void setInDomain(const BOOLEAN b) { inDomain=b; }
};

#endif
