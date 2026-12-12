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
//
// Author(s) : Jane Tournois, Pierre Alliez
//

// References:
// [TOUR2010b] Tournois, J., Alliez, P. and Devillers, O. "2D Centroidal Voronoi
//     Tessellations with Constraints". Numerical Mathematics: Theory, Methods
//     and Applications 3(2), 2010, pp. 212-222.

#ifndef CGAL_MESH_2_MESH_SIZING_FIELD_H
#define CGAL_MESH_2_MESH_SIZING_FIELD_H

#include "java/lang/Math.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/centroidalVoronoi/_SizingField2.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/planar/_PlanarConstructions.h"

/**
 * Sizing function of a mesh, that keeps the size that it has at the beginning. The size of a
 * vertex is the mean length of its incident edges in the domain, and it is interpolated in the
 * faces. It has the role of the sizing function μ in section [TOUR2010b].3. The one that section
 * [TOUR2010b].4 uses is different: it is obtained from the sizes at the boundary of the domain.
 */
template <typename Tr, bool NeedVertexUpdate = true>
class _MeshSizingField
  : public virtual _SizingField2<Tr>
{
  // Types
  typedef typename Tr::Point         Point2;

  typedef typename Tr::VertexHandle      VertexHandle;
  typedef typename Tr::FaceHandle        FaceHandle;
  typedef typename Tr::Edge               Edge;

public:
  /**
   * Constructor
   */
  _MeshSizingField(Tr& triangulation)
  : triangulation(triangulation)
  , lastFace()
  {
    init();
  }

  /**
   * Returns size at point `p`.
   */
  double operator()(const Point2& p) const
  { return this->operator()(p, lastFace); }

  /**
   * Returns size at point `p`.
   */
  double operator()(const Point2& p, const FaceHandle& c) const
  {
    const FaceHandle fh = triangulation.locate(p,c);
    lastFace = fh;

    if ( !triangulation.isInfinite(fh) )
      return interpolateOnFaceVertices(p,fh);
    else
      return interpolateOnEdgeVertices(p,fh);
  }

  /**
   * Fill sizing field with actual size inside the triangulation
   */
  void init()
  {
    for(typename Tr::FiniteVerticesIterator
        vit = triangulation.finiteVerticesBegin() ;
        vit != triangulation.finiteVerticesEnd() ;
        ++vit )
    {
      vit->setSizingInfo(averageIncidentEdgeLength(vit));
    }
  }

private:
  /**
   * Returns size at point `p`, by interpolation inside facet.
   */
  double interpolateOnFaceVertices(const Point2&
                                  , const FaceHandle& f) const
  {
    // Interpolate value using tet vertices values
    const double& sa = f->vertex(0)->getSizingInfo();
    const double& sb = f->vertex(1)->getSizingInfo();
    const double& sc = f->vertex(2)->getSizingInfo();

    return ((sa + sb + sc) / 3.);
  }

  /**
   * Returns size at point `p`, by interpolation inside edge
   * (`f` is assumed to be an infinite face)
   */
  double interpolateOnEdgeVertices(const Point2&
                                  , const FaceHandle& f) const
  {
    int finiteI = -1;
    for(int i = 0; i < 3; ++i)
    {
      if(!triangulation.isInfinite(f, i))
        finiteI = i;
    }

    const double& sa = f->vertex(triangulation.cw(finiteI))->getSizingInfo();
    const double& sb = f->vertex(triangulation.ccw(finiteI))->getSizingInfo();

    return 0.5 * (sa + sb);
  }

  double averageIncidentEdgeLength(const VertexHandle& v) const
  {
    typename Tr::EdgeCirculator ec = triangulation.incidentEdges(v);
    typename Tr::EdgeCirculator end = ec;

    double sumOfLengths(0.);
    unsigned int nb = 0;
    do
    {
      Edge e = *ec;
      if(triangulation.isInfinite(e))
        continue;

      FaceHandle f1 = e.first;
      FaceHandle f2 = e.first->neighbor(e.second);
      if(f1->isInDomain() || f2->isInDomain())
      {
        sumOfLengths += length(e);
        ++nb;
      }
    }
    while(++ec != end);
    // nb == 0 could happen if there is an isolated point.
    if( 0 != nb )
      return sumOfLengths/nb;
    else
     // Use outside faces to compute size of point
      return 1.;//todo
  }

  double length(const Edge& e) const
  {
    Point2 p1 = e.first->vertex(Tr::cw(e.second))->point();
    Point2 p2 = e.first->vertex(Tr::ccw(e.second))->point();
    return java::Math::sqrt(_PlanarConstructions::squaredDistance(p1, p2));
  }

private:
  /// The triangulation
  Tr& triangulation;
  /// A face_handle that is used to accelerate location queries
  mutable FaceHandle lastFace;
};

#endif // CGAL_MESH_2_MESH_SIZING_FIELD_H
