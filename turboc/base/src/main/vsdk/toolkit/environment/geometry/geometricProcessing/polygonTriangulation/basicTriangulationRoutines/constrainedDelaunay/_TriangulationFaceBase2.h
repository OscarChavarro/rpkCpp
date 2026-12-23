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

  _TriangulationFaceBase2(VertexHandle v0,
                          VertexHandle v1,
                          VertexHandle v2)
    : _TriangulationDsFaceBase2(v0,v1,v2) {}

  _TriangulationFaceBase2(VertexHandle v0,
                          VertexHandle v1,
                          VertexHandle v2,
                          FaceHandle n0,
                          FaceHandle n1,
                          FaceHandle n2)
    : _TriangulationDsFaceBase2(v0,v1,v2,n0,n1,n2) {}

  static int ccw(int i) {return _TriangulationCwCcw2::ccw(i);}
  static int  cw(int i) {return _TriangulationCwCcw2::cw(i);}
};

#endif //CGAL_TRNG_FACE_BASE_2_H
