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

#ifndef CGAL_TRNG_FACE_BASE_2_H
#define CGAL_TRNG_FACE_BASE_2_H

#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/triangulationDataStructure/_TriangulationDsFaceBase2.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/triangulationDataStructure/_TriangulationUtils2.h"

class _TriangulationFaceBase2
  : public _TriangulationDsFaceBase2
{
public:
  _TriangulationFaceBase2()
       : _TriangulationDsFaceBase2() {}

  /// ARENA: `v0Ref`, `v1Ref`, `v2Ref`: vertex of the `_CompactContainer` of the triangulation;
  /// valid until it is erased.
  _TriangulationFaceBase2(VertexHandle v0Ref,
                          VertexHandle v1Ref,
                          VertexHandle v2Ref)
    : _TriangulationDsFaceBase2(v0Ref,v1Ref,v2Ref) {}

  /// ARENA: `v0Ref`, `v1Ref`, `v2Ref`: vertex of the `_CompactContainer` of the triangulation;
  /// valid until it is erased.
  /// ARENA: `n0Ref`, `n1Ref`, `n2Ref`: face of the `_CompactContainer` of the triangulation; valid
  /// until it is erased.
  _TriangulationFaceBase2(VertexHandle v0Ref,
                          VertexHandle v1Ref,
                          VertexHandle v2Ref,
                          FaceHandle n0Ref,
                          FaceHandle n1Ref,
                          FaceHandle n2Ref)
    : _TriangulationDsFaceBase2(v0Ref,v1Ref,v2Ref,n0Ref,n1Ref,n2Ref) {}

  static int ccw(int i) {return _TriangulationCwCcw2::ccw(i);}
  static int  cw(int i) {return _TriangulationCwCcw2::cw(i);}
};

#endif //CGAL_TRNG_FACE_BASE_2_H
