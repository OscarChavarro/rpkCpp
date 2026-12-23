// Copyright (c) 2004  INRIA Sophia-Antipolis (France).
// All rights reserved.
//
// This file is part of CGAL (www.cgal.org).
//
// $URL$
// $Id$
// SPDX-License-Identifier: GPL-3.0-or-later OR LicenseRef-Commercial
//
//
// Author(s)     : Laurent RINEAU

// References:
// [SHEW2002] Shewchuk, J. R. "Delaunay Refinement Algorithms for Triangular
//     Mesh Generation". Computational Geometry 22(1-3), 2002, pp. 21-74.

#ifndef CGAL_TRIANGLE_BADNESS_H
#define CGAL_TRIANGLE_BADNESS_H

/**
 * OVERSIZED is for the faces that are too large. They are split even if that creates shorter
 * edges in a cluster: condition B of section [SHEW2002].6.3.
 */
enum _TriangleBadness { GOOD, SKINNY, OVERSIZED };

#endif // CGAL_TRIANGLE_BADNESS_H
