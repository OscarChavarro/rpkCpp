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

#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/triangulationDataStructure/_TriangulationDsFaceBase2.h"

_TriangulationDsFaceBase2 ::
_TriangulationDsFaceBase2()
  : timeStamp(0), containerMark(0)
{
  setVertices();
  setNeighbors();
}

_TriangulationDsFaceBase2 ::
_TriangulationDsFaceBase2( VertexHandle v0,
                           VertexHandle v1,
                           VertexHandle v2)
  : timeStamp(0), containerMark(0)
{
  setVertices(v0, v1, v2);
  setNeighbors();
}

_TriangulationDsFaceBase2 ::
_TriangulationDsFaceBase2(VertexHandle v0,
                          VertexHandle v1,
                          VertexHandle v2,
                          FaceHandle n0,
                          FaceHandle n1,
                          FaceHandle n2)
  : timeStamp(0), containerMark(0)
{
  setVertices(v0, v1, v2);
  setNeighbors(n0, n1, n2);
}

void
_TriangulationDsFaceBase2 ::
reorient()
{
  //exchange the vertices 0 and 1
  setVertices (vertices[1],vertices[0],vertices[2]);
  setNeighbors(neighbors[1],neighbors[0],neighbors[2]);
}
