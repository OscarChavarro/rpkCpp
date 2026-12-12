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

#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/constrainedDelaunay/_ConstrainedDelaunayTriangulationFaceBase2.h"

template <class Fb = _ConstrainedDelaunayTriangulationFaceBase2<> >
class _DelaunayMeshFaceBase2 : public Fb
{
public:
  typedef typename Fb::VertexHandle VertexHandle;
  typedef typename Fb::FaceHandle FaceHandle;

  template < typename TDS2 >
  struct RebindTDS {
    typedef typename Fb::template RebindTDS<TDS2>::Other Fb2;
    typedef _DelaunayMeshFaceBase2<Fb2> Other;
  };

protected:
  bool inDomain;

public:
  _DelaunayMeshFaceBase2(): Fb(), inDomain(false) {}

  _DelaunayMeshFaceBase2(VertexHandle v0,
                         VertexHandle v1,
                         VertexHandle v2)
    : Fb(v0,v1,v2), inDomain(false) {}

  _DelaunayMeshFaceBase2(VertexHandle v0,
                         VertexHandle v1,
                         VertexHandle v2,
                         FaceHandle n0,
                         FaceHandle n1,
                         FaceHandle n2)
    : Fb(v0,v1,v2,n0,n1,n2), inDomain(false) {}

  inline
  bool isInDomain() const { return inDomain; }

  inline
  void setInDomain(const bool b) { inDomain=b; }
};

#endif
