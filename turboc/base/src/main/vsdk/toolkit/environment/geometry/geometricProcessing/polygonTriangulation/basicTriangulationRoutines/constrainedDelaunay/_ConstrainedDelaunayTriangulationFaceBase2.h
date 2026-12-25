// Copyright (c) 2013 INRIA Sophia-Antipolis (France),
//               2014-2015 GeometryFactory (France).
// All rights reserved.
//
// This file is part of CGAL (www.cgal.org).
//
// $URL$
// $Id$
// SPDX-License-Identifier: GPL-3.0-or-later OR LicenseRef-Commercial
//
// Author(s) : Jane Tournois, Raul Gallegos
//

// References:
// [TOUR2010b] Tournois, J., Alliez, P. and Devillers, O. "2D Centroidal Voronoi
//     Tessellations with Constraints". Numerical Mathematics: Theory, Methods
//     and Applications 3(2), 2010, pp. 212-222.

#ifndef CGAL_CDT_FACE_BASE_2_H
#define CGAL_CDT_FACE_BASE_2_H

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/triangulationDataStructure/_HandlePair.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/constrainedDelaunay/_ConstrainedTriangulationFaceBase2.h"

/**
 * Adds to the face the results of algorithm [TOUR2010b].1: whether it is blind (definition
 * [TOUR2010b].2.1), and the constrained edge that separates it from its circumcenter. See
 * `_BoundedVoronoiDiagram`.
 */
class _ConstrainedDelaunayTriangulationFaceBase2
  : public _ConstrainedTriangulationFaceBase2
{
public:
  typedef _HandlePair<_DelaunayMeshFaceBase2*, int>  EdgeCdt;

private:
  BOOLEAN blind;
  EdgeCdt blindingConstraint;

public:
  _ConstrainedDelaunayTriangulationFaceBase2()
    : _ConstrainedTriangulationFaceBase2(),
      blind(FALSE)
  {
  }
  /// ARENA: `v1Ref`, `v2Ref`, `v3Ref`: vertex of the `_CompactContainer` of the triangulation;
  /// valid until it is erased.
  _ConstrainedDelaunayTriangulationFaceBase2( VertexHandle v1Ref,
                                              VertexHandle v2Ref,
                                              VertexHandle v3Ref)
    : _ConstrainedTriangulationFaceBase2(v1Ref,v2Ref,v3Ref),
      blind(FALSE)
  {
  }
  /// ARENA: `v1Ref`, `v2Ref`, `v3Ref`: vertex of the `_CompactContainer` of the triangulation;
  /// valid until it is erased.
  /// ARENA: `f1Ref`, `f2Ref`, `f3Ref`: face of the `_CompactContainer` of the triangulation; valid
  /// until it is erased.
  _ConstrainedDelaunayTriangulationFaceBase2( VertexHandle v1Ref,
                                              VertexHandle v2Ref,
                                              VertexHandle v3Ref,
                                              FaceHandle f1Ref,
                                              FaceHandle f2Ref,
                                              FaceHandle f3Ref)
    : _ConstrainedTriangulationFaceBase2(v1Ref,v2Ref,v3Ref,f1Ref,f2Ref,f3Ref),
      blind(FALSE)
  {
  }

  /** Definition [TOUR2010b].2.1: sees its circumcenter or not? */
  BOOLEAN isBlind() const { return blind; }
  void setBlind(const BOOLEAN b){ blind = b; }

  /**
   * If blind, the constrained edge that prevents the face to see its circumcenter: S_f in algorithm
   * [TOUR2010b].2.
   */
  EdgeCdt getBlindingConstraint() const { return blindingConstraint; }
  void setBlindingConstraint(const EdgeCdt& e) { blindingConstraint = e; }
};

#endif //CGAL_CDT_FACE_BASE_2_H
