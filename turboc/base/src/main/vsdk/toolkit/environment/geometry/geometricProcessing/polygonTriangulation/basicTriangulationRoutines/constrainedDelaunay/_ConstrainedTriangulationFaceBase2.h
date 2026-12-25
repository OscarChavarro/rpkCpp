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

#ifndef CGAL_CSTR_TRNG_FACE_BASE_2_H
#define CGAL_CSTR_TRNG_FACE_BASE_2_H

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/constrainedDelaunay/_TriangulationFaceBase2.h"

/**
 * Adds to the face the status of its edges: `constrainedEdges[i]` says whether the edge opposite to
 * the vertex i is constrained. The edges are implicit, so each status is stored in the two faces of
 * the edge, as described in section [BOIS2002].3.
 */
class _ConstrainedTriangulationFaceBase2
  :  public _TriangulationFaceBase2
{
protected:
  BOOLEAN constrainedEdges[3];

public:
  _ConstrainedTriangulationFaceBase2()
    : _TriangulationFaceBase2()
  {
    setConstraints(FALSE,FALSE,FALSE);
  }

  /// ARENA: `v0Ref`, `v1Ref`, `v2Ref`: vertex of the `_CompactContainer` of the triangulation;
  /// valid until it is erased.
  _ConstrainedTriangulationFaceBase2(VertexHandle v0Ref,
                                     VertexHandle v1Ref,
                                     VertexHandle v2Ref)
    : _TriangulationFaceBase2(v0Ref,v1Ref,v2Ref)
  {
    setConstraints(FALSE,FALSE,FALSE);
  }

  /// ARENA: `v0Ref`, `v1Ref`, `v2Ref`: vertex of the `_CompactContainer` of the triangulation;
  /// valid until it is erased.
  /// ARENA: `n0Ref`, `n1Ref`, `n2Ref`: face of the `_CompactContainer` of the triangulation; valid
  /// until it is erased.
  _ConstrainedTriangulationFaceBase2(VertexHandle v0Ref,
                                     VertexHandle v1Ref,
                                     VertexHandle v2Ref,
                                     FaceHandle n0Ref,
                                     FaceHandle n1Ref,
                                     FaceHandle n2Ref)
    : _TriangulationFaceBase2(v0Ref,v1Ref,v2Ref,n0Ref,n1Ref,n2Ref)
  {
    setConstraints(FALSE,FALSE,FALSE);
  }

  BOOLEAN isConstrained(int i) const ;
  void setConstraints(BOOLEAN c0, BOOLEAN c1, BOOLEAN c2) ;
  void setConstraint(int i, BOOLEAN b);
  void reorient();
  void ccwPermute();
  void cwPermute();
};

inline void
_ConstrainedTriangulationFaceBase2::
setConstraints(BOOLEAN c0, BOOLEAN c1, BOOLEAN c2)
{
  constrainedEdges[0]=c0;
  constrainedEdges[1]=c1;
  constrainedEdges[2]=c2;
}

inline void
_ConstrainedTriangulationFaceBase2::
setConstraint(int i, BOOLEAN b)
{
  constrainedEdges[i] = b;
}

inline BOOLEAN
_ConstrainedTriangulationFaceBase2::
isConstrained(int i) const
{
  return(constrainedEdges[i]);
}

inline void
_ConstrainedTriangulationFaceBase2::
reorient()
{
  _TriangulationFaceBase2::reorient();
  setConstraints(constrainedEdges[1],constrainedEdges[0],constrainedEdges[2]);
}

inline void
_ConstrainedTriangulationFaceBase2::
ccwPermute()
{
  _TriangulationFaceBase2::ccwPermute();
  setConstraints(constrainedEdges[2],constrainedEdges[0],constrainedEdges[1]);
}

inline void
_ConstrainedTriangulationFaceBase2::
cwPermute()
{
  _TriangulationFaceBase2::cwPermute();
  setConstraints(constrainedEdges[1],constrainedEdges[2],constrainedEdges[0]);
}

#endif //CGAL_CSTR_TRNG_FACE_BASE_2_H
