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
_TriangulationDsEdgeIterator2(const Tds * tds)
 :  dataStructure(tds)
{
  edge.second = 0;
  if (dataStructure->dimension()<= 0) {
    pos = dataStructure->faces().end();       // there is no edge
    return;
  }
  pos = dataStructure->faces().begin();
  if (dataStructure->dimension() == 1) edge.second = 2;
    while ( pos != dataStructure->faces().end() && !associatedEdge())
      increment();
}

_TriangulationDsEdgeIterator2::
_TriangulationDsEdgeIterator2(const Tds * tds, int )
  : dataStructure(tds)
{
  pos = tds->faces().end();
  edge.second = 0;
  if (dataStructure->dimension() == 1) {edge.second = 2;}
}

BOOLEAN
_TriangulationDsEdgeIterator2::
operator==(const EdgeIterator& fi) const
{
  return dataStructure == fi.dataStructure  && pos == fi.pos  && edge.second == fi.edge.second;
}

void
_TriangulationDsEdgeIterator2::
increment()
{
  if (dataStructure->dimension() == 1) ++pos;
  else  if (edge.second == 2) {edge.second =  0; ++pos;}
  else       edge.second += 1;
  return;
}

BOOLEAN
_TriangulationDsEdgeIterator2::
associatedEdge()
{
  if (dataStructure->dimension() == 1) {return TRUE;}
  return isHandleLess((FaceHandle)pos, pos->neighbor(edge.second));
}

_TriangulationDsEdgeIterator2&
_TriangulationDsEdgeIterator2::
operator++()
{
  do     increment();
  while( pos != dataStructure->faces().end() && !associatedEdge());
  return *this;
}

_TriangulationDsEdgeIterator2::Edge&
_TriangulationDsEdgeIterator2::
operator*() const
{
  EdgeIterator* self = (EdgeIterator*)this;
  self->edge.first = pos;
  return self->edge;
}
