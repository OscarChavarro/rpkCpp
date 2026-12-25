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
_TriangulationDsFaceBase2( VertexHandle v0Ref,
                           VertexHandle v1Ref,
                           VertexHandle v2Ref)
  : timeStamp(0), containerMark(0)
{
  setVertices(v0Ref, v1Ref, v2Ref);
  setNeighbors();
}

_TriangulationDsFaceBase2 ::
_TriangulationDsFaceBase2(VertexHandle v0Ref,
                          VertexHandle v1Ref,
                          VertexHandle v2Ref,
                          FaceHandle n0Ref,
                          FaceHandle n1Ref,
                          FaceHandle n2Ref)
  : timeStamp(0), containerMark(0)
{
  setVertices(v0Ref, v1Ref, v2Ref);
  setNeighbors(n0Ref, n1Ref, n2Ref);
}

void
_TriangulationDsFaceBase2 ::
reorient()
{
  //exchange the vertices 0 and 1
  setVertices (verticesRef[1],verticesRef[0],verticesRef[2]);
  setNeighbors(neighborsRef[1],neighborsRef[0],neighborsRef[2]);
}
