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

#ifndef CGAL_BAD_TRIANGLE_QUEUE_H
#define CGAL_BAD_TRIANGLE_QUEUE_H

#include <stddef.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/constrainedDelaunay/_DelaunayMeshFaceBase2.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/triangulationDataStructure/_HandleMap.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/delaunayRefinement/_DelaunayMeshSizeCriteria2.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/delaunayRefinement/_Treap.h"

/**
 * Faces sorted by their quality, the worst one first. It is the priority queue of skinny triangles
 * that section [RUPP1995].6 proposes to find the smallest angle of the mesh, and the set
 * to_be_refined of the level of the faces (section [RINE2007].3.1).
 *
 * The result of the refinement depends on the order of the faces with the same quality, which is
 * not the one of their insertion. The articles do not define it. The place of a new face among them
 * depends on the next face by position, that is the first one whose vertices go after the ones of
 * the new face:
 * - if the next face has the same quality, the new one goes just before it;
 * - if the next face is worse, the new one goes before all of its equals;
 * - if the next face is better, or there is not any, it goes after all of them.
 */
class _BadTriangleQueue
{
public:
  /**
   * Face of the queue.
   *
   * C++ port note: it is public, as the orders, because the legacy compilers do not accept private
   * classes as arguments of the templates.
   */
  class Entry {
  public:
    _DelaunayMeshFaceBase2* face;
    _DelaunayMeshSizeCriteria2::Quality quality;
    _TreapNode<_BadTriangleQueue::Entry*>* positionNode;
    _TreapNode<_BadTriangleQueue::Entry*>* qualityNode;

    Entry(_DelaunayMeshFaceBase2* f, const _DelaunayMeshSizeCriteria2::Quality& q)
      : face(f), quality(q), positionNode(NULL), qualityNode(NULL) {}
  };

  class PositionLess : public _TreapOrder<_BadTriangleQueue::Entry*> {
  public:
    virtual BOOLEAN goesBefore(_BadTriangleQueue::Entry* const& a,
                               _BadTriangleQueue::Entry* const& b) const;
  };

  class IsWorse : public _TreapOrder<_BadTriangleQueue::Entry*> {
  public:
    virtual BOOLEAN goesBefore(_BadTriangleQueue::Entry* const& a,
                               _BadTriangleQueue::Entry* const& b) const
    {
      return a->quality < b->quality;
    }
  };

  class IsNotBetter : public _TreapOrder<_BadTriangleQueue::Entry*> {
  public:
    virtual BOOLEAN goesBefore(_BadTriangleQueue::Entry* const& a,
                               _BadTriangleQueue::Entry* const& b) const
    {
      return !(b->quality < a->quality);
    }
  };

  typedef _DelaunayMeshFaceBase2* FaceHandle;
  typedef _DelaunayMeshSizeCriteria2::Quality Quality;

  _BadTriangleQueue() : entries((_BadTriangleQueue::Entry*)NULL) {}

  ~_BadTriangleQueue() { clear(); }

  BOOLEAN empty() const { return byQuality.isEmpty(); }

  void clear()
  {
    while(!empty())
      popFront();
  }

  // Does nothing if the face was already in the queue.
  void insert(const FaceHandle& face, const Quality& quality);

  // Does nothing if the face is not in the queue. The vertices of the face must
  // be the ones that it had when it was inserted.
  void erase(const FaceHandle& face);

  const FaceHandle& front() const { return byQuality.first()->value->face; }
  const Quality& frontQuality() const { return byQuality.first()->value->quality; }

  void popFront()
  {
    const FaceHandle face = front();
    erase(face);
  }

private:
  _BadTriangleQueue(const _BadTriangleQueue&);
  _BadTriangleQueue& operator=(const _BadTriangleQueue&);

  _Treap<_BadTriangleQueue::Entry*> byPosition;
  _Treap<_BadTriangleQueue::Entry*> byQuality;
  // Null for the faces that are not in the queue.
  _HandleMap<_DelaunayMeshFaceBase2*, _BadTriangleQueue::Entry*> entries;
};

#endif // CGAL_BAD_TRIANGLE_QUEUE_H
