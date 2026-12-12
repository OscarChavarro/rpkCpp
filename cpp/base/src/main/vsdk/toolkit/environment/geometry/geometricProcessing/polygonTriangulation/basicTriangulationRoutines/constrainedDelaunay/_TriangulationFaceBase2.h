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

#ifndef CGAL_TRIANGULATION_FACE_BASE_2_H
#define CGAL_TRIANGULATION_FACE_BASE_2_H

template < typename Fb = _TriangulationDsFaceBase2<> >
class _TriangulationFaceBase2
  : public Fb
{
public:
  typedef typename Fb::VertexHandle                   VertexHandle;
  typedef typename Fb::FaceHandle                     FaceHandle;

  template < typename TDS2 >
  struct RebindTDS {
    typedef typename Fb::template RebindTDS<TDS2>::Other  Fb2;
    typedef _TriangulationFaceBase2<Fb2>             Other;
  };

public:
  _TriangulationFaceBase2()
       : Fb() {}

  _TriangulationFaceBase2(VertexHandle v0,
                          VertexHandle v1,
                          VertexHandle v2)
    : Fb(v0,v1,v2) {}

  _TriangulationFaceBase2(VertexHandle v0,
                          VertexHandle v1,
                          VertexHandle v2,
                          FaceHandle n0,
                          FaceHandle n1,
                          FaceHandle n2)
    : Fb(v0,v1,v2,n0,n1,n2) {}

  static int ccw(int i) {return _TriangulationCwCcw2::ccw(i);}
  static int  cw(int i) {return _TriangulationCwCcw2::cw(i);}
};

#endif //CGAL_TRIANGULATION_FACE_BASE_2_H
