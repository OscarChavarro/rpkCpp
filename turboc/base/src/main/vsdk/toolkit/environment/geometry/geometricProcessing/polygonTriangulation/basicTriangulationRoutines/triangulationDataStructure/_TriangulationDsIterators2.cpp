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

#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/triangulationDataStructure/_TriangulationDataStructure2.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/triangulationDataStructure/_TriangulationDsIterators2.h"

// Edge iterator implementation

_TriangulationDsEdgeIterator2::
_TriangulationDsEdgeIterator2(const Tds * tdsRef)
 :  dataStructureRef(tdsRef)
{
  edge.setSecond(0);
  if (dataStructureRef->dimension()<= 0) {
    pos = dataStructureRef->faces().end();       // there is no edge
    return;
  }
  pos = dataStructureRef->faces().begin();
  if (dataStructureRef->dimension() == 1) edge.setSecond(2);
    while ( pos != dataStructureRef->faces().end() && !associatedEdge())
      increment();
}

_TriangulationDsEdgeIterator2::
_TriangulationDsEdgeIterator2(const Tds * tdsRef, int )
  : dataStructureRef(tdsRef)
{
  pos = tdsRef->faces().end();
  edge.setSecond(0);
  if (dataStructureRef->dimension() == 1) {edge.setSecond(2);}
}

BOOLEAN
_TriangulationDsEdgeIterator2::
operator==(const EdgeIterator& fi) const
{
  return dataStructureRef == fi.dataStructureRef  && pos == fi.pos  && edge.getSecond() == fi.edge.getSecond();
}

void
_TriangulationDsEdgeIterator2::
increment()
{
  if (dataStructureRef->dimension() == 1) ++pos;
  else  if (edge.getSecond() == 2) {edge.setSecond(0); ++pos;}
  else       edge.setSecond(edge.getSecond() + 1);
  return;
}

BOOLEAN
_TriangulationDsEdgeIterator2::
associatedEdge()
{
  if (dataStructureRef->dimension() == 1) {return TRUE;}
  return isHandleLess((FaceHandle)pos, pos->neighbor(edge.getSecond()));
}

_TriangulationDsEdgeIterator2&
_TriangulationDsEdgeIterator2::
operator++()
{
  do     increment();
  while( pos != dataStructureRef->faces().end() && !associatedEdge());
  return *this;
}

_TriangulationDsEdgeIterator2::Edge&
_TriangulationDsEdgeIterator2::
operator*() const
{
  /// BORROW: this object; valid in this function; never deleted here.
  EdgeIterator* selfRef = (EdgeIterator*)this;
  selfRef->edge.setFirst(pos);
  return selfRef->edge;
}
