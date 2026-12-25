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
_TriangulationDsFaceCirculator2(VertexHandle vRef, FaceHandle fRef)
  : centerRef(vRef), posRef(fRef)
{
  if (centerRef == NULL) posRef = NULL;
  else if ( posRef == NULL) posRef = vRef->face();

  if (posRef == NULL|| posRef->dimension() < 2) {
    centerRef = NULL ; posRef = NULL; return;}
}

_TriangulationDsFaceCirculator2&
_TriangulationDsFaceCirculator2 ::
operator++()
{
  int i = posRef->index(centerRef);
  posRef = posRef->neighbor(ccw(i));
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
   int i = posRef->index(centerRef);
   posRef = posRef->neighbor(cw(i));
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
  return (centerRef == fc.centerRef) &&  (posRef == fc.posRef);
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
return (centerRef == NULL ||  posRef == NULL );
}

_TriangulationDsEdgeCirculator2 ::
_TriangulationDsEdgeCirculator2(VertexHandle vRef, FaceHandle fRef)
    : edgeIndex(0), centerRef(vRef), posRef(fRef)
{
  if (centerRef == NULL) { posRef = NULL;}
  else if (posRef== NULL) {posRef = vRef->face();}

  if (posRef == NULL || posRef->dimension() < 1){
    edgeIndex = 0; centerRef = NULL; posRef = NULL;return;}
  int i = posRef->index(centerRef);
  if (posRef->dimension() == 2) {edgeIndex = ccw(i);}
  else {edgeIndex = 2;}
  return;
}

_TriangulationDsEdgeCirculator2&
_TriangulationDsEdgeCirculator2 ::
operator++()
{
  int i = posRef->index(centerRef);
  if (posRef->dimension() == 1) {
    posRef = posRef->neighbor(i == 0 ? 1 : 0);
    return *this;
  }
  else{
    posRef = posRef->neighbor(ccw(i));
    i = posRef->index(centerRef);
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
  return (centerRef == vc.centerRef) &&  (edgeIndex == vc.edgeIndex) && (posRef == vc.posRef);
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
  return (centerRef == NULL || posRef == NULL);
}
