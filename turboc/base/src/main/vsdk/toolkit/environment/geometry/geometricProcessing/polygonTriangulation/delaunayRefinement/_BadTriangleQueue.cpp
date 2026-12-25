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
goesBefore(_BadTriangleQueue::Entry* const& aRef,
           _BadTriangleQueue::Entry* const& bRef) const
{
  for(int i = 0; i < 3; ++i) {
    const int order = _PlanarPredicates::compareXY(aRef->getFace()->vertex(i)->point(),
                                                  bRef->getFace()->vertex(i)->point());
    if(order != 0)
      return order < 0;
  }
  return FALSE;
}

void
_BadTriangleQueue::
insert(const FaceHandle& faceRef, const Quality& quality)
{
  if(entries.get(faceRef) != NULL)
    return;

  /// OWN: handed to `entries`; deleted in `_BadTriangleQueue::erase`.
  Entry* entry = new Entry(faceRef, quality);
  entry->setPositionNode(byPosition.add(entry, PositionLess()));
  /// ARENA: node of the treap `byPosition`; deleted by the treap.
  _TreapNode<_BadTriangleQueue::Entry*>* nextRef = byPosition.next(entry->getPositionNode());
  if(nextRef == NULL || quality < nextRef->getValue()->getQuality())
    entry->setQualityNode(byQuality.add(entry, IsWorse()));
  else if(nextRef->getValue()->getQuality() < quality)
    entry->setQualityNode(byQuality.add(entry, IsNotBetter()));
  else
    entry->setQualityNode(byQuality.addBefore(entry, nextRef->getValue()->getQualityNode()));
  entries.get(faceRef) = entry;
}

void
_BadTriangleQueue::
erase(const FaceHandle& faceRef)
{
  /// OWN: entry of `entries` for this face; taken out and deleted here.
  Entry* entry = entries.get(faceRef);
  if(entry == NULL)
    return;
  byPosition.remove(entry->getPositionNode());
  byQuality.remove(entry->getQualityNode());
  entries.get(faceRef) = NULL;
  delete entry;
}
