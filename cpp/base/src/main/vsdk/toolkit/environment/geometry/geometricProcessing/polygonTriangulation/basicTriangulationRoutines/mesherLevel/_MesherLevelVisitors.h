// Copyright (c) 2005  INRIA Sophia-Antipolis (France).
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

#ifndef CGAL_MESHER_LEVEL_VISITORS_H
#define CGAL_MESHER_LEVEL_VISITORS_H

/**
 * Trivial visitor whose methods do nothing: Null_visitor from section [RINE2007].3.2. The visitors
 * update the sets of elements to be refined of the other levels when one of them inserts a point.
 * They are linked with `previousLevel`, in the same way as the levels (figure [RINE2007].1). See
 * `_EncroachedSubsegmentsLevelVisitor`.
 */
class _NullMeshVisitor
{
public:

  const _NullMeshVisitor& previousLevel() const
  {
    return *this;
  }

  template <typename E, typename P>
  void beforeConflicts(E, P) const {}

  template <typename E, typename P, typename Z>
  void beforeInsertion(E, P, const Z&) const {}

  template <typename V>
  void afterInsertion(V) const {}

  template <typename E, typename P, typename Z>
  void afterNoInsertion(E, P, const Z&) const {}
}; // end class _NullMeshVisitor

#endif // CGAL_MESHER_LEVEL_VISITORS_H
