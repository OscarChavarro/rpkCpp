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
// Author(s)     : Jane Tournois

#ifndef CGAL_DELAUNAY_VERTEX_BASE_2_H
#define CGAL_DELAUNAY_VERTEX_BASE_2_H

template <class Vb = _TriangulationVertexBase2<> >
class _DelaunayMeshVertexBase2 : public Vb
{
public:
  template < typename TDS2 >
  struct RebindTDS {
    typedef typename Vb::template RebindTDS<TDS2>::Other Vb2;
    typedef _DelaunayMeshVertexBase2<Vb2> Other;
  };

protected:
  double sizingInfo;

public:
  _DelaunayMeshVertexBase2()
    : Vb()
    , sizingInfo(0.)
  {}

  void setSizingInfo(const double& s)
  {
    sizingInfo = s;
  }
  const double& getSizingInfo() const { return sizingInfo; }
};

#endif
