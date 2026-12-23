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

#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/constrainedDelaunay/_DelaunayMeshFaceBase2.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/constrainedDelaunay/_DelaunayMeshVertexBase2.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/triangulationDataStructure/_TriangulationDsCirculators2.h"

_TriangulationDsFaceCirculator2 ::
_TriangulationDsFaceCirculator2(VertexHandle v, FaceHandle f)
  : center(v), pos(f)
{
  if (center == NULL) pos = NULL;
  else if ( pos == NULL) pos = v->face();

  if (pos == NULL|| pos->dimension() < 2) {
    center = NULL ; pos = NULL; return;}
}

_TriangulationDsFaceCirculator2&
_TriangulationDsFaceCirculator2 ::
operator++()
{
  int i = pos->index(center);
  pos = pos->neighbor(ccw(i));
  return *this;
}

_TriangulationDsFaceCirculator2
_TriangulationDsFaceCirculator2 ::
operator++(int)
{
  FaceCirculator tmp(*this);
  ++(*this);
  return tmp;
}

_TriangulationDsFaceCirculator2&
_TriangulationDsFaceCirculator2 ::
operator--()
{
   int i = pos->index(center);
   pos = pos->neighbor(cw(i));
   return *this;
}

_TriangulationDsFaceCirculator2
_TriangulationDsFaceCirculator2 ::
operator--(int)
{
  FaceCirculator tmp(*this);
  --(*this);
  return tmp;
}

BOOLEAN
_TriangulationDsFaceCirculator2 ::
operator==(const FaceCirculator &fc) const
{
  return (center == fc.center) &&  (pos == fc.pos);
}

BOOLEAN
_TriangulationDsFaceCirculator2 ::
operator!=(const FaceCirculator &fc) const
{
return ! (*this == fc);
}

BOOLEAN
_TriangulationDsFaceCirculator2 ::
isEmpty() const
{
return (center == NULL ||  pos == NULL );
}

_TriangulationDsEdgeCirculator2 ::
_TriangulationDsEdgeCirculator2(VertexHandle v, FaceHandle f)
    : edgeIndex(0), center(v), pos(f)
{
  if (center == NULL) { pos = NULL;}
  else if (pos== NULL) {pos = v->face();}

  if (pos == NULL || pos->dimension() < 1){
    edgeIndex = 0; center = NULL; pos = NULL;return;}
  int i = pos->index(center);
  if (pos->dimension() == 2) {edgeIndex = ccw(i);}
  else {edgeIndex = 2;}
  return;
}

_TriangulationDsEdgeCirculator2&
_TriangulationDsEdgeCirculator2 ::
operator++()
{
  int i = pos->index(center);
  if (pos->dimension() == 1) {
    pos = pos->neighbor(i == 0 ? 1 : 0);
    return *this;
  }
  else{
    pos = pos->neighbor(ccw(i));
    i = pos->index(center);
    edgeIndex = ccw(i);
  }
  return *this;
}

_TriangulationDsEdgeCirculator2
_TriangulationDsEdgeCirculator2 ::
operator++(int)
{
  EdgeCirculator tmp(*this);
  ++(*this);
  return tmp;
}

BOOLEAN
_TriangulationDsEdgeCirculator2 ::
operator==(const EdgeCirculator &vc) const
{
  return (center == vc.center) &&  (edgeIndex == vc.edgeIndex) && (pos == vc.pos);
}

BOOLEAN
_TriangulationDsEdgeCirculator2 ::
operator!=(const EdgeCirculator &vc) const
{
  return ! (*this == vc);
}

BOOLEAN
_TriangulationDsEdgeCirculator2 ::
isEmpty() const
{
  return (center == NULL || pos == NULL);
}
