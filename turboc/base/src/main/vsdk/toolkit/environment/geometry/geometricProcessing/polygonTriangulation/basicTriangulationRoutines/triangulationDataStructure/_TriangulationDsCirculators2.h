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
//                 Menelaos Karavelas <mkaravel@cse.nd.edu>

#ifndef CGAL_TRNG_DS_CIRCULATORS_2_H
#define CGAL_TRNG_DS_CIRCULATORS_2_H

#include <stddef.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/triangulationDataStructure/_HandlePair.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/triangulationDataStructure/_TriangulationUtils2.h"

// See _TriangulationDsVertexBase2.
class _DelaunayMeshVertexBase2;
class _DelaunayMeshFaceBase2;

class _TriangulationDsFaceCirculator2
  : public _TriangulationCwCcw2

{
public:
  typedef _TriangulationDsFaceCirculator2 FaceCirculator;
  typedef _DelaunayMeshFaceBase2          Face;
  typedef _DelaunayMeshFaceBase2*         FaceHandle;
  typedef _DelaunayMeshVertexBase2*       VertexHandle;

private:
  /// ARENA: vertex of the `_CompactContainer` of the triangulation; valid until it is erased.
  VertexHandle centerRef;
  /// ARENA: face of the `_CompactContainer` of the triangulation; valid until it is erased.
  FaceHandle    posRef;

public:

  /// ARENA: `vRef`: vertex of the `_CompactContainer` of the triangulation; valid until it is
  /// erased.
  /// ARENA: `fRef`: face of the `_CompactContainer` of the triangulation; valid until it is erased.
  _TriangulationDsFaceCirculator2(VertexHandle vRef,
                                  FaceHandle fRef = NULL);

  FaceCirculator& operator++();
  FaceCirculator operator++(int);
  FaceCirculator& operator--();
  FaceCirculator operator--(int);

  BOOLEAN operator==(const FaceCirculator &fc) const;
  BOOLEAN operator!=(const FaceCirculator &fc) const;

  // C++ port note: it is also the comparison with a null pointer of cpp.
  BOOLEAN isEmpty() const;

  /// ARENA (return): face of the `_CompactContainer` of the triangulation; valid until it is
  /// erased.
  Face*
  operator->() const
  {
    return posRef;
  }

  /// ARENA (return): face of the `_CompactContainer` of the triangulation; valid until it is
  /// erased.
  operator FaceHandle() const {return posRef;}
};

class _TriangulationDsEdgeCirculator2 :
  public _TriangulationCwCcw2
{
public:
  typedef _TriangulationDsEdgeCirculator2  EdgeCirculator;
  typedef _HandlePair<_DelaunayMeshFaceBase2*, int> Edge;
  typedef _DelaunayMeshFaceBase2*         FaceHandle;
  typedef _DelaunayMeshVertexBase2*       VertexHandle;

private:
  int edgeIndex;
  /// ARENA: vertex of the `_CompactContainer` of the triangulation; valid until it is erased.
  VertexHandle centerRef;
  /// ARENA: face of the `_CompactContainer` of the triangulation; valid until it is erased.
  FaceHandle  posRef;
  Edge edge;

public:
  _TriangulationDsEdgeCirculator2()
    : edgeIndex(0), centerRef(NULL), posRef(NULL)
  {}

  /// ARENA: `vRef`: vertex of the `_CompactContainer` of the triangulation; valid until it is
  /// erased.
  /// ARENA: `fRef`: face of the `_CompactContainer` of the triangulation; valid until it is erased.
  _TriangulationDsEdgeCirculator2( VertexHandle vRef,
                                   FaceHandle fRef = NULL);

  EdgeCirculator& operator++();
  EdgeCirculator operator++(int);

  BOOLEAN operator==(const EdgeCirculator &vc) const;
  BOOLEAN operator!=(const EdgeCirculator &vc) const;
  // C++ port note: in cpp it is the comparison with a null pointer.
  BOOLEAN isEmpty() const;

  /// BORROW (return): address of the attribute `edge`; valid until the circulator moves or dies.
  Edge*  operator->() const {
    /// BORROW: a member, `edge`; valid in this function; never deleted here.
    Edge* resultRef = &((EdgeCirculator*)this)->edge;
    resultRef->setFirst(posRef);
    resultRef->setSecond(edgeIndex);
    return resultRef;
  }

  Edge& operator*() const {
    return *operator->();
  }
};

#endif //CGAL_TRNG_DS_CIRCULATORS_2_H
