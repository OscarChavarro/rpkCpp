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
// [SHEW2015] Shewchuk, J. R. and Brown, B. C. "Fast Segment Insertion and
//     Incremental Construction of Constrained Delaunay Triangulations".
//     Computational Geometry 48(8), 2015, pp. 554-574.
// [DEVI2002] Devillers, O., Pion, S. and Teillaud, M. "Walking in a
//     Triangulation". International Journal of Foundations of Computer Science
//     13(2), 2002, pp. 181-199.

#ifndef CGAL_LINE_FACE_CIRCULATOR_2_H
#define CGAL_LINE_FACE_CIRCULATOR_2_H

#include <stddef.h>

#include "vsdk/toolkit/common/linealAlgebra/Vector2Dd.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/triangulationDataStructure/_TriangulationDsCirculators2.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/triangulationDataStructure/_TriangulationUtils2.h"

class _Triangulation2;

/**
 * Walk through the faces that are crossed by the ray from a vertex to a point. It is the one that
 * section [SHEW2015].3 uses to find the triangles that a new constraint crosses. It is the straight
 * walk of section [DEVI2002].3.1.
 *
 * `State` says how the line enters in the face and how it leaves it, through a vertex or through
 * an edge. That way it also handles the degenerate cases, where the line goes through a vertex or
 * along an edge (section [DEVI2002].3.3).
 */
//  < class Gt, class Tds >
class _TriangulationLineFaceCirculator2
  :   public _TriangulationCwCcw2
{
public:

  typedef _TriangulationLineFaceCirculator2 LineFaceCirculator;
  typedef _Triangulation2                     Triangulation;
  typedef _DelaunayMeshFaceBase2              Face;
  typedef _DelaunayMeshVertexBase2*           VertexHandle;
  typedef _DelaunayMeshFaceBase2*             FaceHandle;
  typedef _TriangulationDsFaceCirculator2     FaceCirculator;

  typedef Vector2Dd                           Point;

   enum State {UNDEFINED = -1,
               VERTEX_VERTEX,
               VERTEX_EDGE,
               EDGE_VERTEX,
               EDGE_EDGE};

private:
  /// ARENA: face of the `_CompactContainer` of the triangulation; valid until it is erased.
  FaceHandle posRef;
  /// BORROW: triangulation of the caller; must outlive this object; never deleted here.
  const Triangulation* triangulationRef;
  State state;
  int vertexIndex;
  Point origin, target;

public:

  /// ARENA: `vRef`: vertex of the `_CompactContainer` of the triangulation; valid until it is
  /// erased.
  /// BORROW: `trRef`: kept in attribute `triangulationRef` (see its owner); never deleted here.
  _TriangulationLineFaceCirculator2(VertexHandle vRef,
                                    const Triangulation* trRef,
                                    const Point& dir);

  LineFaceCirculator&   operator++() ;
  /// ARENA (return): face of the `_CompactContainer` of the triangulation; valid until it is
  /// erased.
  Face*                   operator->() {return posRef;}
  /// ARENA (return): face of the `_CompactContainer` of the triangulation; valid until it is
  /// erased.
  operator FaceHandle() const {return posRef;}

private:
  void increment();
};

#endif //CGAL_LINE_FACE_CIRCULATOR_2_H
