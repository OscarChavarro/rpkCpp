// Copyright (c) 2013 INRIA Sophia-Antipolis (France),
//               2014-2015 GeometryFactory (France).
// All rights reserved.
//
// This file is part of CGAL (www.cgal.org).
//
// $URL$
// $Id$
// SPDX-License-Identifier: GPL-3.0-or-later OR LicenseRef-Commercial
//
// Author(s) : Jane Tournois, Raul Gallegos, Pierre Alliez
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

#ifndef CGAL_CENTROID_RELOCATION_H
#define CGAL_CENTROID_RELOCATION_H

#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/centroidalVoronoi/_BoundedVoronoiDiagram.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/planar/_PlanarConstructions.h"

/**
 * Displacement of a vertex in an iteration of Lloyd's method: step 2 of section [DU1999].5.2,
 * with the cells of the bounded Voronoi diagram (section [TOUR2010b].3).
 *
 * The centroid is the best position for the generator of a given cell. Section [LLOY1982].IV shows
 * it in one dimension: the energy of the cell is its moment of inertia around the generator (the
 * "quantum" of the article), that has its minimum at the center of mass.
 */
template<typename CDT,
         typename SizingField_>
class _CentroidRelocation
{
  typedef typename CDT::VertexHandle          VertexHandle;
  typedef typename CDT::Point                 Point2;

public:
  typedef SizingField_ SizingField;

public:
  /**
   * Vector from the vertex x to the centroid x* of its cell V, defined in section [TOUR2010b].3
   * as the integral of y ρ(y) divided by the integral of ρ(y), both over V. The first one is
   * `integralOfYRho`, that is relative to the vertex x, and the second one is `integralOfRho`.
   *
   * A null vector leaves the vertex where it is. That is the case of the vertices with incident
   * constraints, that are not relocated (section [TOUR2010b].2).
   *
   * The integrals are approximated with a simpler quadrature than the one of section
   * [TOUR2010b].3. Only its first step is done: the cell is divided in the triangles that join
   * its vertices with the generator. Those triangles are not bisected until there are n of them
   * (10 to 100 in the article), and the density is evaluated once for each triangle, at its
   * centroid, instead of at the midpoints of its three edges.
   */
  Vector2Dd operator()(VertexHandle v,
                       const CDT& cdt,
                       const SizingField& sizingField) const
  {
    if(cdt.areThereIncidentConstraints(v))
      return Vector2Dd();

    const Point2 x = v->point();
    Vector2Dd integralOfYRho;
    double integralOfRho = 0;

    const java::ArrayList<Point2> cell = _BoundedVoronoiDiagram<CDT>(cdt).boundedCell(v);
    if(cell.isEmpty())
      return Vector2Dd(); //center of mass is at infinity!

    for(long i = 0; i < cell.size(); ++i)
    {
      const Point2& source = cell.get(i);
      const Point2& target = cell.get((i + 1) % cell.size());

      // Quadrature with one point, y, for the triangle x source target
      const Point2 y = _PlanarConstructions::centroid(x, source, target);
      const double area = java::Math::abs(
        _PlanarConstructions::signedArea(x, source, target));
      const double mass = area * rho(y, sizingField);

      integralOfYRho = integralOfYRho.add(y.subtract(x).multiply(mass));
      integralOfRho += mass;
    }

    // x* - x
    return Vector2Dd(integralOfYRho.x / integralOfRho, integralOfYRho.y / integralOfRho);
  }

private:
  /**
   * Density ρ that gives cells of size μ = `sizingField`(y). From section [TOUR2010b].3, they are
   * linked by a power d+2 in d dimensions: ρ = 1/μ^(d+2). The copy of the article in
   * doc/references prints the two functions exchanged, μ = 1/ρ^(d+2).
   *
   * The sense that is implemented here is the one of section [DU1999].6.4.1, for one dimension:
   * the energy of all the cells tends to be the same, and it is proportional to ρ s^3, so the
   * size is proportional to ρ^(-1/3). It is also the asymptotic result of section
   * [LLOY1982].VIII: the number of quanta for each unit of length is proportional to ρ^(1/3).
   */
  double rho(const Point2& y,
             const SizingField& sizingField) const
  {
    const double mu = sizingField(y);

    // 1 / μ^(d+2), with d = 2
    return 1/(mu*mu*mu*mu);
  }
};

#endif //CGAL_CENTROID_RELOCATION_H
