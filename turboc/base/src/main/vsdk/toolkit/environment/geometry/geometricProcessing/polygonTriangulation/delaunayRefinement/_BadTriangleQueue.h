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
  private:
    /// ARENA: face of the `_CompactContainer` of the triangulation; valid until it is erased.
    _DelaunayMeshFaceBase2* faceRef;
    _DelaunayMeshSizeCriteria2::Quality quality;
    /// ARENA: node of the treap `byPosition`; deleted by the treap.
    _TreapNode<_BadTriangleQueue::Entry*>* positionNodeRef;
    /// ARENA: node of the treap `byQuality`; deleted by the treap.
    _TreapNode<_BadTriangleQueue::Entry*>* qualityNodeRef;

  public:
    /// BORROW: `fRef`: kept in attribute `faceRef` (see its owner); never deleted here.
    Entry(_DelaunayMeshFaceBase2* fRef, const _DelaunayMeshSizeCriteria2::Quality& q)
      : faceRef(fRef), quality(q), positionNodeRef(NULL), qualityNodeRef(NULL) {}

    /// ARENA (return): face of the `_CompactContainer` of the triangulation; valid until it is
    /// erased.
    _DelaunayMeshFaceBase2* const& getFace() const { return faceRef; }
    const _DelaunayMeshSizeCriteria2::Quality& getQuality() const { return quality; }
    /// ARENA (return): node of the treap `byPosition`; deleted by the treap.
    _TreapNode<_BadTriangleQueue::Entry*>* getPositionNode() const { return positionNodeRef; }
    /// ARENA: `nodeRef`: node of the treap `byPosition`; deleted by the treap.
    void setPositionNode(_TreapNode<_BadTriangleQueue::Entry*>* nodeRef) { positionNodeRef = nodeRef; }
    /// ARENA (return): node of the treap `byQuality`; deleted by the treap.
    _TreapNode<_BadTriangleQueue::Entry*>* getQualityNode() const { return qualityNodeRef; }
    /// ARENA: `nodeRef`: node of the treap `byQuality`; deleted by the treap.
    void setQualityNode(_TreapNode<_BadTriangleQueue::Entry*>* nodeRef) { qualityNodeRef = nodeRef; }
  };

  class PositionLess : public _TreapOrder<_BadTriangleQueue::Entry*> {
  public:
    /// BORROW: `aRef`, `bRef`: valid during the call; never deleted here.
    virtual BOOLEAN goesBefore(_BadTriangleQueue::Entry* const& aRef,
                               _BadTriangleQueue::Entry* const& bRef) const;
  };

  class IsWorse : public _TreapOrder<_BadTriangleQueue::Entry*> {
  public:
    /// BORROW: `aRef`, `bRef`: valid during the call; never deleted here.
    virtual BOOLEAN goesBefore(_BadTriangleQueue::Entry* const& aRef,
                               _BadTriangleQueue::Entry* const& bRef) const
    {
      return aRef->getQuality() < bRef->getQuality();
    }
  };

  class IsNotBetter : public _TreapOrder<_BadTriangleQueue::Entry*> {
  public:
    /// BORROW: `aRef`, `bRef`: valid during the call; never deleted here.
    virtual BOOLEAN goesBefore(_BadTriangleQueue::Entry* const& aRef,
                               _BadTriangleQueue::Entry* const& bRef) const
    {
      return !(bRef->getQuality() < aRef->getQuality());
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
  /// ARENA: `faceRef`: face of the `_CompactContainer` of the triangulation; valid until it is
  /// erased.
  void insert(const FaceHandle& faceRef, const Quality& quality);

  // Does nothing if the face is not in the queue. The vertices of the face must
  // be the ones that it had when it was inserted.
  /// ARENA: `faceRef`: face of the `_CompactContainer` of the triangulation; valid until it is
  /// erased.
  void erase(const FaceHandle& faceRef);

  /// ARENA (return): face of the `_CompactContainer` of the triangulation; valid until it is
  /// erased.
  const FaceHandle& front() const { return byQuality.first()->getValue()->getFace(); }
  const Quality& frontQuality() const { return byQuality.first()->getValue()->getQuality(); }

  void popFront()
  {
    /// ARENA: face of the `_CompactContainer` of the triangulation; valid until it is erased.
    const FaceHandle faceRef = front();
    erase(faceRef);
  }

private:
  _BadTriangleQueue(const _BadTriangleQueue&);
  _BadTriangleQueue& operator=(const _BadTriangleQueue&);

  /// ARENA: the same entries of `entries`; taken out here before `erase` deletes them.
  _Treap<_BadTriangleQueue::Entry*> byPosition;
  /// ARENA: the same entries of `entries`; taken out here before `erase` deletes them.
  _Treap<_BadTriangleQueue::Entry*> byQuality;
  // Null for the faces that are not in the queue.
  /// OWN: elements deleted in `_BadTriangleQueue::erase`, also called by `clear`.
  _HandleMap<_DelaunayMeshFaceBase2*, _BadTriangleQueue::Entry*> entries;
};

#endif // CGAL_BAD_TRIANGLE_QUEUE_H
