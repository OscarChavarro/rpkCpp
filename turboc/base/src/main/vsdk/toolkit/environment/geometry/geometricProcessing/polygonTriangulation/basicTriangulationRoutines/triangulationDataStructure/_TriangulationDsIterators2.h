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

#ifndef CGAL_TRNG_DS_ITERATORS_2_H
#define CGAL_TRNG_DS_ITERATORS_2_H

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/triangulationDataStructure/_CompactContainer.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/triangulationDataStructure/_HandlePair.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/constrainedDelaunay/_DelaunayMeshFaceBase2.h"

class _TriangulationDataStructure2;

class _TriangulationDsEdgeIterator2
{
public:
  typedef _TriangulationDataStructure2                       Tds;
  typedef _HandlePair<_DelaunayMeshFaceBase2*, int>          Edge;
  typedef _CompactContainerIterator<_DelaunayMeshFaceBase2>  FaceIterator;
  typedef _DelaunayMeshFaceBase2*                            FaceHandle;

  typedef _TriangulationDsEdgeIterator2  EdgeIterator;

private:
const Tds* dataStructure;
FaceIterator pos;
Edge edge;

public:
  _TriangulationDsEdgeIterator2(const Tds * tds);
  _TriangulationDsEdgeIterator2(const Tds* tds, int );

  BOOLEAN  operator==(const EdgeIterator& fi) const ;
  BOOLEAN  operator!=(const EdgeIterator& fi) const {return !(*this== fi);}
  EdgeIterator&    operator++();
  Edge&     operator*() const ;

private:
  void increment();
  BOOLEAN associatedEdge();
};

#endif //CGAL_TRNG_DS_ITERATORS_2_H
