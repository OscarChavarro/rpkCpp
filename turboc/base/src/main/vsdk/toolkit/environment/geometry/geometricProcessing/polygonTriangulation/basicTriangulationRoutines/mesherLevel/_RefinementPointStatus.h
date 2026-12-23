// Copyright (c) 2004-2005  INRIA Sophia-Antipolis (France).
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

#ifndef CGAL_REFINEMENT_POINT_STATUS_H
#define CGAL_REFINEMENT_POINT_STATUS_H

/**
 * Result of testing a refinement point. The first three have the names of section [RINE2007].4.1.
 * The others are used by the three-dimensional meshers of CGAL.
 */
enum _RefinementPointStatus {
  PERMITTED = 0
  , REJECTED
  , REJECTED_FOREVER
  , THE_FACET_TO_REFINE_IS_NOT_IN_ITS_CONFLICT_ZONE
  , ELEMENT_WAS_A_ZOMBIE
  , COULD_NOT_LOCK_ZONE
  , COULD_NOT_LOCK_ELEMENT
};

#endif // CGAL_REFINEMENT_POINT_STATUS_H
