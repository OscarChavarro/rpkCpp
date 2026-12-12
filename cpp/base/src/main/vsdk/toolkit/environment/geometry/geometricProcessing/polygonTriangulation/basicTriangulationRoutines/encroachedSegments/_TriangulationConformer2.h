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

#ifndef CGAL_TRIANGULATION_CONFORMER_2_H
#define CGAL_TRIANGULATION_CONFORMER_2_H

#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/encroachedSegments/_EncroachedSubsegmentsLevelWithClusters.h"

/**
 * Splits the constrained edges of a triangulation until all of them satisfy a
 * criterion.
 *
 * It applies only the first of the two rules of the refinement algorithm of section [SHEW2000].3:
 * the segments that are encroached are split. No triangle is split because of its shape. What
 * counts as encroached is given by the criterion. The small angles of the input are handled with
 * the clusters of section [SHEW2000].6.
 *
 * In the design of section [RINE2007].3.2, it is a single mesher level, whose previous level and
 * whose visitor are the null ones.
 *
 * \param Tr The type of the triangulation.
 * \param EncroachmentCriterion The criterion, as in `_EncroachedSubsegmentsLevelBase`.
 */
template <typename Tr, typename EncroachmentCriterion>
class _TriangulationConformer2
{
  _NullMesherLevel nullLevel;
  _NullMeshVisitor nullVisitor;
  _SubsegmentClusters<Tr> clusters;
  _EncroachedSubsegmentsLevelWithClusters<Tr, EncroachmentCriterion> subsegmentsLevel;

public:
  _TriangulationConformer2(Tr& triangulation)
    : nullLevel(), nullVisitor(),
      clusters(triangulation),
      subsegmentsLevel(triangulation, clusters, nullLevel)
  {
  }

  void makeConforming()
  {
    clusters.createClusters();
    subsegmentsLevel.scanTriangulation();
    subsegmentsLevel.refine(nullVisitor);
  }
}; // end _TriangulationConformer2

#endif // CGAL_TRIANGULATION_CONFORMER_2_H
