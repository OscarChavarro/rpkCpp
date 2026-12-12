// Copyright (c) 2014-2015 GeometryFactory (France).
// All rights reserved.
//
// This file is part of CGAL (www.cgal.org).
//
// $URL$
// $Id$
// SPDX-License-Identifier: GPL-3.0-or-later OR LicenseRef-Commercial
//
// Author(s) : Jane Tournois
//

// References:
// [LLOY1982] Lloyd, S. P. "Least Squares Quantization in PCM". IEEE
//     Transactions on Information Theory 28(2), 1982, pp. 129-137.
// [DU1999] Du, Q., Faber, V. and Gunzburger, M. "Centroidal Voronoi
//     Tessellations: Applications and Algorithms". SIAM Review 41(4), 1999,
//     pp. 637-676.
// [TOUR2010b] Tournois, J., Alliez, P. and Devillers, O. "2D Centroidal Voronoi
//     Tessellations with Constraints". Numerical Mathematics: Theory, Methods
//     and Applications 3(2), 2010, pp. 212-222.

#ifndef CGAL_LLOYD_METHOD_H
#define CGAL_LLOYD_METHOD_H

#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/centroidalVoronoi/_LloydIteration.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/centroidalVoronoi/_CentroidRelocation.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/centroidalVoronoi/_MeshSizingField.h"
#include "java/util/ArrayList.txx"

/*!
 * @ingroup PkgMesh2Functions
 *
 * The function `optimizeWithLloydMethod()` is a mesh optimization process
 * based on the minimization of a global energy function.
 *
 * In `optimizeWithLloydMethod()`, the minimized global energy may be interpreted
 * as the \f$ L^1\f$-norm of the error achieved
 * when the function \f$ x^2\f$ is interpolated on the mesh domain
 * using a piecewise linear function which is linear
 * in each cell of the Voronoi diagram of the mesh vertices.
 *
 * The optimizer `optimizeWithLloydMethod()` works in iterative steps.
 * At each iteration, mesh vertices are moved into
 * positions that bring to zero the energy gradient
 * and the Delaunay triangulation is updated.
 * Vertices on the mesh boundaries are not moved.
 *
 * It is the "Method I" of section [LLOY1982].VI, that was defined for the quantization of signals
 * in one dimension, as described for any dimension in section [DU1999].5.2. The energy is the
 * functional E from section [TOUR2010b].3: the sum, for all the cells, of the integral of
 * ρ(y) |y - x|^2, where x is the generator of the cell. A centroidal Voronoi tessellation, where
 * each generator is the centroid of its cell, is a critical point of E.
 *
 * @tparam CDT is required to be or derive from `_ConstrainedDelaunayTriangulation2`,
 * with vertex base and face base of its underlying `_TriangulationDataStructure2`
 * being models of `_DelaunayMeshVertexBase2` and `_DelaunayMeshFaceBase2`, respectively.
 *
 * @param cdt the initial mesh that will be modified by the algorithm to represent the final optimized mesh.
 * @param maxIterations limit on the number of performed iterations, at least 1
 * @param seeds points used to define the domain to mesh: the union of the
 * bounded connected components including at least one seed
 * @param frozenPoints positions of vertices that do not move, besides the ones
 * with incident constraints (not in CGAL)
 *
 * A vertex whose displacement is less than 0.001 times the length of its
 * shortest incident edge is frozen, and the process stops when that happens to
 * all of the vertices in the last iteration.
 *
 * \sa `refineDelaunayMesh()`
 */
template<typename CDT>
void
optimizeWithLloydMethod(CDT& cdt,
                        const long maxIterations,
                        const java::ArrayList<typename CDT::Point>& seeds,
                        const java::ArrayList<typename CDT::Point>& frozenPoints)
{
  typedef _MeshSizingField<CDT>           Sizing;
  typedef _CentroidRelocation<CDT, Sizing>        Mv;
  typedef _LloydIteration<CDT, Mv> Optimizer;

  const double convergenceRatio = 0.001;
  const double freezeBound = 0.001;

  Optimizer lloyd(cdt, convergenceRatio, freezeBound);
  lloyd.setSeeds(seeds, true);
  lloyd.setFrozenPoints(frozenPoints);
  lloyd(maxIterations);
}

#endif
