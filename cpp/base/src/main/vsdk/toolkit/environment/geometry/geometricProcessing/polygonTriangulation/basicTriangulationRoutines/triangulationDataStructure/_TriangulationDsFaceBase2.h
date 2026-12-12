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

#ifndef CGAL_TRIANGULATION_DS_FACE_BASE_2_H
#define CGAL_TRIANGULATION_DS_FACE_BASE_2_H

#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/triangulationDataStructure/_DummyTds2.h"

/**
 * Face as described in section [BOIS2002].3: the pointers to its three vertices and to its three
 * neighbors, indexed in counterclockwise order, where the neighbor i is opposite to the vertex i
 * (figure [BOIS2002].2). It is part of the bottom layer of section [BOIS2002].4.2.
 *
 * In the article, the base classes only exchange void pointers. Here they know the types of the
 * handles, because `RebindTDS` instantiates them again with the final data structure.
 */
template < typename TDS = void>
class _TriangulationDsFaceBase2
{
public:
  typedef TDS                          TriangulationDataStructure;
  typedef typename TDS::VertexHandle  VertexHandle;
  typedef typename TDS::FaceHandle    FaceHandle;

private:
  VertexHandle vertices[3];
  FaceHandle neighbors[3];
  long timeStamp;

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
  bool hasVertex(VertexHandle v) const;
  bool hasVertex(VertexHandle v, int& i) const ;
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
  void * forCompactContainer() const {return neighbors[0].forCompactContainer(); }
  void forCompactContainer(void* p) { neighbors[0].forCompactContainer(p);}
};

template <class TDS>
_TriangulationDsFaceBase2<TDS> ::
_TriangulationDsFaceBase2()
{
  setVertices();
  setNeighbors();
}

template <class TDS>
_TriangulationDsFaceBase2<TDS> ::
_TriangulationDsFaceBase2( VertexHandle v0,
                           VertexHandle v1,
                           VertexHandle v2)
{
  setVertices(v0, v1, v2);
  setNeighbors();
}

template <class TDS>
_TriangulationDsFaceBase2<TDS> ::
_TriangulationDsFaceBase2(VertexHandle v0,
                          VertexHandle v1,
                          VertexHandle v2,
                          FaceHandle n0,
                          FaceHandle n1,
                          FaceHandle n2)
{
  setVertices(v0, v1, v2);
  setNeighbors(n0, n1, n2);
}

template <class TDS>
inline
typename _TriangulationDsFaceBase2<TDS>::VertexHandle
_TriangulationDsFaceBase2<TDS>::
vertex(int i) const
{
  return vertices[i];
}

template <class TDS>
inline bool
_TriangulationDsFaceBase2<TDS> ::
hasVertex(VertexHandle v) const
{
  return (vertices[0] == v) || (vertices[1] == v) || (vertices[2]== v);
}

template <class TDS>
inline bool
_TriangulationDsFaceBase2<TDS> ::
hasVertex(VertexHandle v, int& i) const
{
  if (v == vertices[0]) {
    i = 0;
    return true;
  }
  if (v == vertices[1]) {
    i = 1;
    return true;
  }
  if (v == vertices[2]) {
    i = 2;
    return true;
  }
  return false;
}

template <class TDS>
inline int
_TriangulationDsFaceBase2<TDS> ::
index(VertexHandle v) const
{
  if (v == vertices[0]) return 0;
  if (v == vertices[1]) return 1;
  return 2;
}

template <class TDS>
inline
typename _TriangulationDsFaceBase2<TDS>::FaceHandle
_TriangulationDsFaceBase2<TDS>::
neighbor(int i) const
{
  return neighbors[i];
}

template <class TDS>
inline int
_TriangulationDsFaceBase2<TDS> ::
index(FaceHandle n) const
{
  if (n == neighbors[0]) return 0;
  if (n == neighbors[1]) return 1;
  return 2;
}

template <class TDS>
inline void
_TriangulationDsFaceBase2<TDS> ::
setVertex(int i, VertexHandle v)
{
  vertices[i] = v;
}

template <class TDS>
inline void
_TriangulationDsFaceBase2<TDS> ::
setNeighbor(int i, FaceHandle n)
{
  neighbors[i] = n;
}

template <class TDS>
inline void
_TriangulationDsFaceBase2<TDS> ::
setVertices()
{
  vertices[0] = vertices[1] = vertices[2] = VertexHandle();
}

template <class TDS>
inline void
_TriangulationDsFaceBase2<TDS> ::
setVertices(VertexHandle v0,  VertexHandle v1, VertexHandle v2)
{
  vertices[0] = v0;
  vertices[1] = v1;
  vertices[2] = v2;
}

template <class TDS>
inline void
_TriangulationDsFaceBase2<TDS> ::
setNeighbors()
{
  neighbors[0] = neighbors[1] = neighbors[2] = FaceHandle();
}

template <class TDS>
inline void
_TriangulationDsFaceBase2<TDS> ::
setNeighbors(FaceHandle n0,FaceHandle n1, FaceHandle n2)
{
  neighbors[0] = n0;
  neighbors[1] = n1;
  neighbors[2] = n2;
}

template <class TDS>
void
_TriangulationDsFaceBase2<TDS> ::
reorient()
{
  //exchange the vertices 0 and 1
  setVertices (vertices[1],vertices[0],vertices[2]);
  setNeighbors(neighbors[1],neighbors[0],neighbors[2]);
}

template <class TDS>
inline void
_TriangulationDsFaceBase2<TDS> ::
ccwPermute()
{
  setVertices (vertices[2],vertices[0],vertices[1]);
  setNeighbors(neighbors[2],neighbors[0],neighbors[1]);
}

template <class TDS>
inline void
_TriangulationDsFaceBase2<TDS> ::
cwPermute()
{
  setVertices (vertices[1],vertices[2],vertices[0]);
  setNeighbors(neighbors[1],neighbors[2],neighbors[0]);
}

template < class TDS>
inline  int
_TriangulationDsFaceBase2<TDS> ::
dimension() const
{
  if (vertices[2] != VertexHandle()) {return 2;}
  else return( vertices[1] != VertexHandle() ? 1 : 0);
}

// Specialization for void.
template <>
class _TriangulationDsFaceBase2<void>
{
public:
  typedef _DummyTds2                       TriangulationDataStructure;
  typedef TriangulationDataStructure::VertexHandle   VertexHandle;
  typedef TriangulationDataStructure::FaceHandle     FaceHandle;
  template <typename TDS2>
  struct RebindTDS { typedef _TriangulationDsFaceBase2<TDS2> Other; };
};

#endif //CGAL_DS_TRIANGULATION_FACE_BASE_2_H
