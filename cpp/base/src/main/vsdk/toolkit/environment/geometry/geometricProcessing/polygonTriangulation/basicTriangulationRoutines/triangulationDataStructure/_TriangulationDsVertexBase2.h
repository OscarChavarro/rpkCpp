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

#ifndef CGAL_TRIANGULATION_DS_VERTEX_BASE_2_H
#define CGAL_TRIANGULATION_DS_VERTEX_BASE_2_H

/**
 * Vertex as described in section [BOIS2002].3, with the pointer to one of its incident faces. It is
 * part of the bottom layer of section [BOIS2002].4.2.
 */
template < class TDS = void >
class _TriangulationDsVertexBase2
{
public:
  typedef typename TDS::FaceHandle    FaceHandle;

  _TriangulationDsVertexBase2 ()    : incidentFace()  {}

  FaceHandle face() const { return incidentFace;}
  void setFace(FaceHandle f) { incidentFace = f ;}

  // For use by the _CompactContainer.
  long getTimeStamp() const { return timeStamp; }
  void setTimeStamp(long stamp) { timeStamp = stamp; }
  void *   forCompactContainer() const { return incidentFace.forCompactContainer(); }
  void forCompactContainer(void* p) { incidentFace.forCompactContainer(p); }

private:
  FaceHandle incidentFace;
  long timeStamp;
};

// Specialization for void.
template <>
class _TriangulationDsVertexBase2<void>
{
public:
  template <typename TDS2>
  struct RebindTDS { typedef _TriangulationDsVertexBase2<TDS2> Other; };
};

#endif //CGAL_TRIANGULATION_DS_VERTEX_BASE_2_H
