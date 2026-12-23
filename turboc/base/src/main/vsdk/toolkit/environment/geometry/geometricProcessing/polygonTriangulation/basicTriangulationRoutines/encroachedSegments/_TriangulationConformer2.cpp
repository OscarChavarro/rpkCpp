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
// [SHEW2000] Shewchuk, J. R. "Mesh Generation for Domains with Small Angles".
//     Proc. 16th Annual Symposium on Computational Geometry, ACM, 2000, pp. 1-10.
// [RINE2007] Rineau, L. and Yvinec, M. "A generic software design for Delaunay
//     refinement meshing". Computational Geometry 38(1-2), 2007, pp. 100-110.

#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/encroachedSegments/_TriangulationConformer2.h"

_TriangulationConformer2::
_TriangulationConformer2(_ConstrainedMesh& tr, const _EncroachmentCriterion& criterion)
  : nullLevel(), nullVisitor(),
    clusters(tr),
    subsegmentsLevel(tr, clusters, criterion, nullLevel)
{
}

void
_TriangulationConformer2::
makeConforming()
{
  clusters.createClusters();
  subsegmentsLevel.scanTriangulation();
  subsegmentsLevel.refine(nullVisitor);
}
