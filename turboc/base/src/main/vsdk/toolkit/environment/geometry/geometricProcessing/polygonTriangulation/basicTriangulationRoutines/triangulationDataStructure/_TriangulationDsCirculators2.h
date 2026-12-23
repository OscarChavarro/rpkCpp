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
  VertexHandle center;
  FaceHandle    pos;

public:

  _TriangulationDsFaceCirculator2(VertexHandle v,
                                  FaceHandle f = NULL);

  FaceCirculator& operator++();
  FaceCirculator operator++(int);
  FaceCirculator& operator--();
  FaceCirculator operator--(int);

  BOOLEAN operator==(const FaceCirculator &fc) const;
  BOOLEAN operator!=(const FaceCirculator &fc) const;

  // C++ port note: it is also the comparison with a null pointer of cpp.
  BOOLEAN isEmpty() const;

  Face*
  operator->() const
  {
    return pos;
  }

  operator FaceHandle() const {return pos;}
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
  VertexHandle center;
  FaceHandle  pos;
  Edge edge;

public:
  _TriangulationDsEdgeCirculator2()
    : edgeIndex(0), center(NULL), pos(NULL)
  {}

  _TriangulationDsEdgeCirculator2( VertexHandle v,
                                   FaceHandle f = NULL);

  EdgeCirculator& operator++();
  EdgeCirculator operator++(int);

  BOOLEAN operator==(const EdgeCirculator &vc) const;
  BOOLEAN operator!=(const EdgeCirculator &vc) const;
  // C++ port note: in cpp it is the comparison with a null pointer.
  BOOLEAN isEmpty() const;

  Edge*  operator->() const {
    Edge* result = &((EdgeCirculator*)this)->edge;
    result->first=pos;
    result->second= edgeIndex;
    return result;
  }

  Edge& operator*() const {
    return *operator->();
  }
};

#endif //CGAL_TRNG_DS_CIRCULATORS_2_H
