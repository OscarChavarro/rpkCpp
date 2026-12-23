// Copyright (c) 2003-2007  INRIA Sophia-Antipolis (France).
// All rights reserved.
//
// This file is part of CGAL (www.cgal.org)
//
// $URL$
// $Id$
// SPDX-License-Identifier: LGPL-3.0-or-later OR LicenseRef-Commercial
//
//
// Author(s)     : Laurent RINEAU
// References:
// [RUPP1995] Ruppert, J. "A Delaunay Refinement Algorithm for Quality
//     2-Dimensional Mesh Generation". Journal of Algorithms 18(3), 1995,
//     pp. 548-585.
// [RINE2007] Rineau, L. and Yvinec, M. "A generic software design for Delaunay
//     refinement meshing". Computational Geometry 38(1-2), 2007, pp. 100-110.

#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/constrainedDelaunay/_DelaunayMeshVertexBase2.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/planar/_PlanarPredicates.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/delaunayRefinement/_BadTriangleQueue.h"

BOOLEAN
_BadTriangleQueue::PositionLess::
goesBefore(_BadTriangleQueue::Entry* const& a,
           _BadTriangleQueue::Entry* const& b) const
{
  for(int i = 0; i < 3; ++i) {
    const int order = _PlanarPredicates::compareXY(a->face->vertex(i)->point(),
                                                  b->face->vertex(i)->point());
    if(order != 0)
      return order < 0;
  }
  return FALSE;
}

void
_BadTriangleQueue::
insert(const FaceHandle& face, const Quality& quality)
{
  if(entries.get(face) != NULL)
    return;

  Entry* entry = new Entry(face, quality);
  entry->positionNode = byPosition.add(entry, PositionLess());
  _TreapNode<_BadTriangleQueue::Entry*>* next = byPosition.next(entry->positionNode);
  if(next == NULL || quality < next->value->quality)
    entry->qualityNode = byQuality.add(entry, IsWorse());
  else if(next->value->quality < quality)
    entry->qualityNode = byQuality.add(entry, IsNotBetter());
  else
    entry->qualityNode = byQuality.addBefore(entry, next->value->qualityNode);
  entries.get(face) = entry;
}

void
_BadTriangleQueue::
erase(const FaceHandle& face)
{
  Entry* entry = entries.get(face);
  if(entry == NULL)
    return;
  byPosition.remove(entry->positionNode);
  byQuality.remove(entry->qualityNode);
  entries.get(face) = NULL;
  delete entry;
}
