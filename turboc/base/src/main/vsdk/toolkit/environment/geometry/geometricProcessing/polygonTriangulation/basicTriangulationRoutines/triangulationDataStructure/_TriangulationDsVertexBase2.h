// Copyright (c) 1999,2000,2001,2002,2003  INRIA Sophia-Antipolis (France).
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

#ifndef CGAL_TRNG_DS_VERTEX_BASE_2_H
#define CGAL_TRNG_DS_VERTEX_BASE_2_H

#include <stddef.h>

// The final types, at the end of the inheritance chains of the vertices and
// of the faces. The handles of their elements are pointers to them.
class _DelaunayMeshVertexBase2;
class _DelaunayMeshFaceBase2;

/**
 * Vertex as described in section [BOIS2002].3, with the pointer to one of its incident faces. It is
 * part of the bottom layer of section [BOIS2002].4.2.
 */
class _TriangulationDsVertexBase2
{
public:
  typedef _DelaunayMeshVertexBase2*  VertexHandle;
  typedef _DelaunayMeshFaceBase2*    FaceHandle;

  _TriangulationDsVertexBase2 ()    : incidentFaceRef(NULL), timeStamp(0), containerMark(0)  {}

  /// ARENA (return): face of the `_CompactContainer` of the triangulation; valid until it is
  /// erased.
  FaceHandle face() const { return incidentFaceRef;}
  /// ARENA: `fRef`: face of the `_CompactContainer` of the triangulation; valid until it is erased.
  void setFace(FaceHandle fRef) { incidentFaceRef = fRef ;}

  // For use by the _CompactContainer.
  long getTimeStamp() const { return timeStamp; }
  void setTimeStamp(long stamp) { timeStamp = stamp; }
  /// ARENA (return): place of a block with marks in its low bits; only for the `_CompactContainer`
  /// that owns it.
  void *   forCompactContainer() const { return incidentFaceRef; }
  /// ARENA: `pRef`: place of a block with marks in its low bits; only for the `_CompactContainer`
  /// that owns it.
  void forCompactContainer(void* pRef) { incidentFaceRef = (FaceHandle)pRef; }
  int getContainerMark() const { return containerMark; }
  void setContainerMark(int mark) { containerMark = mark; }

private:
  /// ARENA: face of the `_CompactContainer` of the triangulation; valid until it is erased.
  FaceHandle incidentFaceRef;
  long timeStamp;
  int containerMark;
};

#endif //CGAL_TRNG_DS_VERTEX_BASE_2_H
