// Copyright (c) 2004  INRIA Sophia-Antipolis (France).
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
// [RINE2007] Rineau, L. and Yvinec, M. "A generic software design for Delaunay
//     refinement meshing". Computational Geometry 38(1-2), 2007, pp. 100-110.
// [SHEW2002] Shewchuk, J. R. "Delaunay Refinement Algorithms for Triangular
//     Mesh Generation". Computational Geometry 22(1-3), 2002, pp. 21-74.

#ifndef CGAL_FILTRED_QUEUE_CONTAINER_H
#define CGAL_FILTRED_QUEUE_CONTAINER_H

#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayDeque.h"

/** This container is a filtered queue: front() and empty() use an
    object predicate to test if the element is ok.

    It is the set to_be_refined of a mesher level, as described in section
    [RINE2007].3.1, with its three primitive methods, without an order of
    priority. The elements that disappear from the triangulation are not
    searched in the queue. They are discarded when they arrive to the front,
    as the encroached subsegments in line 38 of figure [SHEW2002].39. */
// C++ port note: the type of the result of the predicate is also a parameter,
// as the legacy compilers do not find it inside of the one of the predicate.
template <class Elt, class Pred, class Result>
class _FilteredQueueContainer
{
private:
  // --- private data ---
  ArrayDeque<Elt> elements;
  Pred test;

public:
  _FilteredQueueContainer(const Pred& p) : elements(), test(p) {}

  void clear()
  {
    elements.clear();
  }

  BOOLEAN isToBeRefinedEmptyImpl()
  {
    if(elements.isEmpty())
      return TRUE;

    while( !test(elements.peekFirst()) )
      {
        elements.removeFirst();
        if( elements.isEmpty() )
          return TRUE;
      }

    return FALSE;
  }

  Result getNextElementImpl()
  {
    while( !test(elements.peekFirst()) )
      elements.removeFirst();
    return test.result();
  }

  void addBadElement(const Elt& e)
  {
    elements.addLast(e);
  }

  void popNextElementImpl()
  {
    elements.removeFirst();
  }
}; // end SimpleQueueContainer

#endif // CGAL_FILTRED_QUEUE_CONTAINER_H
