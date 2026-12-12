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

#ifndef CGAL_CONSTRAINED_TRIANGULATION_FACE_BASE_2_H
#define CGAL_CONSTRAINED_TRIANGULATION_FACE_BASE_2_H

/**
 * Adds to the face the status of its edges: `constrainedEdges[i]` says whether the edge opposite to
 * the vertex i is constrained. The edges are implicit, so each status is stored in the two faces of
 * the edge, as described in section [BOIS2002].3.
 */
template <class Fb = _TriangulationFaceBase2<> >
class _ConstrainedTriangulationFaceBase2
  :  public Fb
{
  typedef Fb                                           Base;
  typedef typename Fb::TriangulationDataStructure    TDS;
public:
  typedef typename TDS::VertexHandle          VertexHandle;
  typedef typename TDS::FaceHandle            FaceHandle;

  template < typename TDS2 >
  struct RebindTDS {
    typedef typename Fb::template RebindTDS<TDS2>::Other    Fb2;
    typedef _ConstrainedTriangulationFaceBase2<Fb2>    Other;
  };

protected:
  bool constrainedEdges[3];

public:
  _ConstrainedTriangulationFaceBase2()
    : Base()
  {
    setConstraints(false,false,false);
  }

  _ConstrainedTriangulationFaceBase2(VertexHandle v0,
                                     VertexHandle v1,
                                     VertexHandle v2)
    : Base(v0,v1,v2)
  {
    setConstraints(false,false,false);
  }

  _ConstrainedTriangulationFaceBase2(VertexHandle v0,
                                     VertexHandle v1,
                                     VertexHandle v2,
                                     FaceHandle n0,
                                     FaceHandle n1,
                                     FaceHandle n2)
    : Base(v0,v1,v2,n0,n1,n2)
  {
    setConstraints(false,false,false);
  }

  bool isConstrained(int i) const ;
  void setConstraints(bool c0, bool c1, bool c2) ;
  void setConstraint(int i, bool b);
  void reorient();
  void ccwPermute();
  void cwPermute();
};

template <class Fb>
inline void
_ConstrainedTriangulationFaceBase2<Fb>::
setConstraints(bool c0, bool c1, bool c2)
{
  constrainedEdges[0]=c0;
  constrainedEdges[1]=c1;
  constrainedEdges[2]=c2;
}

template <class Fb>
inline void
_ConstrainedTriangulationFaceBase2<Fb>::
setConstraint(int i, bool b)
{
  constrainedEdges[i] = b;
}

template <class Fb>
inline bool
_ConstrainedTriangulationFaceBase2<Fb>::
isConstrained(int i) const
{
  return(constrainedEdges[i]);
}

template <class Fb>
inline void
_ConstrainedTriangulationFaceBase2<Fb>::
reorient()
{
  Base::reorient();
  setConstraints(constrainedEdges[1],constrainedEdges[0],constrainedEdges[2]);
}

template <class Fb>
inline void
_ConstrainedTriangulationFaceBase2<Fb>::
ccwPermute()
{
  Base::ccwPermute();
  setConstraints(constrainedEdges[2],constrainedEdges[0],constrainedEdges[1]);
}

template <class Fb>
inline void
_ConstrainedTriangulationFaceBase2<Fb>::
cwPermute()
{
  Base::cwPermute();
  setConstraints(constrainedEdges[1],constrainedEdges[2],constrainedEdges[0]);
}

#endif //CGAL_CONSTRAINED_TRIANGULATION_FACE_BASE_2_H
