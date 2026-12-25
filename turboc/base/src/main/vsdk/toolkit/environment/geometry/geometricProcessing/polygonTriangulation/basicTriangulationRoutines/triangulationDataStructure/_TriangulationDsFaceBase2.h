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
  /// ARENA: vertex of the `_CompactContainer` of the triangulation; valid until it is erased.
  VertexHandle verticesRef[3];
  /// ARENA: face of the `_CompactContainer` of the triangulation; valid until it is erased.
  FaceHandle neighborsRef[3];
  long timeStamp;
  int containerMark;

public:
  _TriangulationDsFaceBase2();
  /// ARENA: `v0Ref`, `v1Ref`, `v2Ref`: vertex of the `_CompactContainer` of the triangulation;
  /// valid until it is erased.
  _TriangulationDsFaceBase2(VertexHandle v0Ref,
                            VertexHandle v1Ref,
                            VertexHandle v2Ref);
  /// ARENA: `v0Ref`, `v1Ref`, `v2Ref`: vertex of the `_CompactContainer` of the triangulation;
  /// valid until it is erased.
  /// ARENA: `n0Ref`, `n1Ref`, `n2Ref`: face of the `_CompactContainer` of the triangulation; valid
  /// until it is erased.
  _TriangulationDsFaceBase2(VertexHandle v0Ref,
                            VertexHandle v1Ref,
                            VertexHandle v2Ref,
                            FaceHandle n0Ref,
                            FaceHandle n1Ref,
                            FaceHandle n2Ref);

  /// ARENA (return): vertex of the `_CompactContainer` of the triangulation; valid until it is
  /// erased.
  VertexHandle vertex(int i) const;
  /// ARENA: `vRef`: vertex of the `_CompactContainer` of the triangulation; valid until it is
  /// erased.
  BOOLEAN hasVertex(VertexHandle vRef) const;
  /// ARENA: `vRef`: vertex of the `_CompactContainer` of the triangulation; valid until it is
  /// erased.
  BOOLEAN hasVertex(VertexHandle vRef, int& i) const ;
  /// ARENA: `vRef`: vertex of the `_CompactContainer` of the triangulation; valid until it is
  /// erased.
  int index(VertexHandle vRef) const ;

  /// ARENA (return): face of the `_CompactContainer` of the triangulation; valid until it is
  /// erased.
  FaceHandle neighbor(int i) const ;
  /// ARENA: `nRef`: face of the `_CompactContainer` of the triangulation; valid until it is erased.
  int index(FaceHandle nRef) const;

  /// ARENA: `vRef`: vertex of the `_CompactContainer` of the triangulation; valid until it is
  /// erased.
  void setVertex(int i, VertexHandle vRef);
  void setVertices();
  /// ARENA: `v0Ref`, `v1Ref`, `v2Ref`: vertex of the `_CompactContainer` of the triangulation;
  /// valid until it is erased.
  void setVertices(VertexHandle v0Ref, VertexHandle v1Ref, VertexHandle v2Ref);
  /// ARENA: `nRef`: face of the `_CompactContainer` of the triangulation; valid until it is erased.
  void setNeighbor(int i, FaceHandle nRef) ;
  void setNeighbors();
  /// ARENA: `n0Ref`, `n1Ref`, `n2Ref`: face of the `_CompactContainer` of the triangulation; valid
  /// until it is erased.
  void setNeighbors(FaceHandle n0Ref, FaceHandle n1Ref, FaceHandle n2Ref);
  void reorient();
  void ccwPermute();
  void cwPermute();

  int dimension() const;

   // For use by the _CompactContainer.
  long getTimeStamp() const { return timeStamp; }
  void setTimeStamp(long stamp) { timeStamp = stamp; }
  /// ARENA (return): place of a block with marks in its low bits; only for the `_CompactContainer`
  /// that owns it.
  void * forCompactContainer() const {return neighborsRef[0]; }
  /// ARENA: `pRef`: place of a block with marks in its low bits; only for the `_CompactContainer`
  /// that owns it.
  void forCompactContainer(void* pRef) { neighborsRef[0] = (FaceHandle)pRef;}
  int getContainerMark() const { return containerMark; }
  void setContainerMark(int mark) { containerMark = mark; }
};

inline
_TriangulationDsFaceBase2::VertexHandle
_TriangulationDsFaceBase2::
vertex(int i) const
{
  return verticesRef[i];
}

inline BOOLEAN
_TriangulationDsFaceBase2 ::
hasVertex(VertexHandle vRef) const
{
  return (verticesRef[0] == vRef) || (verticesRef[1] == vRef) || (verticesRef[2]== vRef);
}

inline BOOLEAN
_TriangulationDsFaceBase2 ::
hasVertex(VertexHandle vRef, int& i) const
{
  if (vRef == verticesRef[0]) {
    i = 0;
    return TRUE;
  }
  if (vRef == verticesRef[1]) {
    i = 1;
    return TRUE;
  }
  if (vRef == verticesRef[2]) {
    i = 2;
    return TRUE;
  }
  return FALSE;
}

inline int
_TriangulationDsFaceBase2 ::
index(VertexHandle vRef) const
{
  if (vRef == verticesRef[0]) return 0;
  if (vRef == verticesRef[1]) return 1;
  return 2;
}

inline
_TriangulationDsFaceBase2::FaceHandle
_TriangulationDsFaceBase2::
neighbor(int i) const
{
  return neighborsRef[i];
}

inline int
_TriangulationDsFaceBase2 ::
index(FaceHandle nRef) const
{
  if (nRef == neighborsRef[0]) return 0;
  if (nRef == neighborsRef[1]) return 1;
  return 2;
}

inline void
_TriangulationDsFaceBase2 ::
setVertex(int i, VertexHandle vRef)
{
  verticesRef[i] = vRef;
}

inline void
_TriangulationDsFaceBase2 ::
setNeighbor(int i, FaceHandle nRef)
{
  neighborsRef[i] = nRef;
}

inline void
_TriangulationDsFaceBase2 ::
setVertices()
{
  verticesRef[0] = verticesRef[1] = verticesRef[2] = NULL;
}

inline void
_TriangulationDsFaceBase2 ::
setVertices(VertexHandle v0Ref,  VertexHandle v1Ref, VertexHandle v2Ref)
{
  verticesRef[0] = v0Ref;
  verticesRef[1] = v1Ref;
  verticesRef[2] = v2Ref;
}

inline void
_TriangulationDsFaceBase2 ::
setNeighbors()
{
  neighborsRef[0] = neighborsRef[1] = neighborsRef[2] = NULL;
}

inline void
_TriangulationDsFaceBase2 ::
setNeighbors(FaceHandle n0Ref,FaceHandle n1Ref, FaceHandle n2Ref)
{
  neighborsRef[0] = n0Ref;
  neighborsRef[1] = n1Ref;
  neighborsRef[2] = n2Ref;
}

inline void
_TriangulationDsFaceBase2 ::
ccwPermute()
{
  setVertices (verticesRef[2],verticesRef[0],verticesRef[1]);
  setNeighbors(neighborsRef[2],neighborsRef[0],neighborsRef[1]);
}

inline void
_TriangulationDsFaceBase2 ::
cwPermute()
{
  setVertices (verticesRef[1],verticesRef[2],verticesRef[0]);
  setNeighbors(neighborsRef[1],neighborsRef[2],neighborsRef[0]);
}

inline  int
_TriangulationDsFaceBase2 ::
dimension() const
{
  if (verticesRef[2] != NULL) {return 2;}
  else return( verticesRef[1] != NULL ? 1 : 0);
}

#endif //CGAL_DS_TRIANGULATION_FACE_BASE_2_H
