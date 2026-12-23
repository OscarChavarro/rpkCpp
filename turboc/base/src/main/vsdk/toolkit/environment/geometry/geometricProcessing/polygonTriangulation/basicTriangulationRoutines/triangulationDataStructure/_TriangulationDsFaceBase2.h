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

// References:
// [BOIS2002] Boissonnat, J.-D. et al. "Triangulations in CGAL". Computational
//     Geometry 22(1-3), 2002, pp. 5-19.

#ifndef CGAL_TRNG_DS_FACE_BASE_2_H
#define CGAL_TRNG_DS_FACE_BASE_2_H

#include <stddef.h>

#include "vsdk/toolkit/common/VSDK.h"

// See _TriangulationDsVertexBase2.
class _DelaunayMeshVertexBase2;
class _DelaunayMeshFaceBase2;

/**
 * Face as described in section [BOIS2002].3: the pointers to its three vertices and to its three
 * neighbors, indexed in counterclockwise order, where the neighbor i is opposite to the vertex i
 * (figure [BOIS2002].2). It is part of the bottom layer of section [BOIS2002].4.2.
 *
 * In the article, the base classes only exchange void pointers. Here they know the types of the
 * handles, that are pointers to the final classes of the vertices and of the faces.
 */
class _TriangulationDsFaceBase2
{
public:
  typedef _DelaunayMeshVertexBase2*  VertexHandle;
  typedef _DelaunayMeshFaceBase2*    FaceHandle;

private:
  VertexHandle vertices[3];
  FaceHandle neighbors[3];
  long timeStamp;
  int containerMark;

public:
  _TriangulationDsFaceBase2();
  _TriangulationDsFaceBase2(VertexHandle v0,
                            VertexHandle v1,
                            VertexHandle v2);
  _TriangulationDsFaceBase2(VertexHandle v0,
                            VertexHandle v1,
                            VertexHandle v2,
                            FaceHandle n0,
                            FaceHandle n1,
                            FaceHandle n2);

  VertexHandle vertex(int i) const;
  BOOLEAN hasVertex(VertexHandle v) const;
  BOOLEAN hasVertex(VertexHandle v, int& i) const ;
  int index(VertexHandle v) const ;

  FaceHandle neighbor(int i) const ;
  int index(FaceHandle n) const;

  void setVertex(int i, VertexHandle v);
  void setVertices();
  void setVertices(VertexHandle v0, VertexHandle v1, VertexHandle v2);
  void setNeighbor(int i, FaceHandle n) ;
  void setNeighbors();
  void setNeighbors(FaceHandle n0, FaceHandle n1, FaceHandle n2);
  void reorient();
  void ccwPermute();
  void cwPermute();

  int dimension() const;

   // For use by the _CompactContainer.
  long getTimeStamp() const { return timeStamp; }
  void setTimeStamp(long stamp) { timeStamp = stamp; }
  void * forCompactContainer() const {return neighbors[0]; }
  void forCompactContainer(void* p) { neighbors[0] = (FaceHandle)p;}
  int getContainerMark() const { return containerMark; }
  void setContainerMark(int mark) { containerMark = mark; }
};

inline
_TriangulationDsFaceBase2::VertexHandle
_TriangulationDsFaceBase2::
vertex(int i) const
{
  return vertices[i];
}

inline BOOLEAN
_TriangulationDsFaceBase2 ::
hasVertex(VertexHandle v) const
{
  return (vertices[0] == v) || (vertices[1] == v) || (vertices[2]== v);
}

inline BOOLEAN
_TriangulationDsFaceBase2 ::
hasVertex(VertexHandle v, int& i) const
{
  if (v == vertices[0]) {
    i = 0;
    return TRUE;
  }
  if (v == vertices[1]) {
    i = 1;
    return TRUE;
  }
  if (v == vertices[2]) {
    i = 2;
    return TRUE;
  }
  return FALSE;
}

inline int
_TriangulationDsFaceBase2 ::
index(VertexHandle v) const
{
  if (v == vertices[0]) return 0;
  if (v == vertices[1]) return 1;
  return 2;
}

inline
_TriangulationDsFaceBase2::FaceHandle
_TriangulationDsFaceBase2::
neighbor(int i) const
{
  return neighbors[i];
}

inline int
_TriangulationDsFaceBase2 ::
index(FaceHandle n) const
{
  if (n == neighbors[0]) return 0;
  if (n == neighbors[1]) return 1;
  return 2;
}

inline void
_TriangulationDsFaceBase2 ::
setVertex(int i, VertexHandle v)
{
  vertices[i] = v;
}

inline void
_TriangulationDsFaceBase2 ::
setNeighbor(int i, FaceHandle n)
{
  neighbors[i] = n;
}

inline void
_TriangulationDsFaceBase2 ::
setVertices()
{
  vertices[0] = vertices[1] = vertices[2] = NULL;
}

inline void
_TriangulationDsFaceBase2 ::
setVertices(VertexHandle v0,  VertexHandle v1, VertexHandle v2)
{
  vertices[0] = v0;
  vertices[1] = v1;
  vertices[2] = v2;
}

inline void
_TriangulationDsFaceBase2 ::
setNeighbors()
{
  neighbors[0] = neighbors[1] = neighbors[2] = NULL;
}

inline void
_TriangulationDsFaceBase2 ::
setNeighbors(FaceHandle n0,FaceHandle n1, FaceHandle n2)
{
  neighbors[0] = n0;
  neighbors[1] = n1;
  neighbors[2] = n2;
}

inline void
_TriangulationDsFaceBase2 ::
ccwPermute()
{
  setVertices (vertices[2],vertices[0],vertices[1]);
  setNeighbors(neighbors[2],neighbors[0],neighbors[1]);
}

inline void
_TriangulationDsFaceBase2 ::
cwPermute()
{
  setVertices (vertices[1],vertices[2],vertices[0]);
  setNeighbors(neighbors[1],neighbors[2],neighbors[0]);
}

inline  int
_TriangulationDsFaceBase2 ::
dimension() const
{
  if (vertices[2] != NULL) {return 2;}
  else return( vertices[1] != NULL ? 1 : 0);
}

#endif //CGAL_DS_TRIANGULATION_FACE_BASE_2_H
