// Copyright (c) 2004-2006  INRIA Sophia-Antipolis (France).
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
// [RINE2007] Rineau, L. and Yvinec, M. "A generic software design for Delaunay
//     refinement meshing". Computational Geometry 38(1-2), 2007, pp. 100-110.
// [SHEW2002] Shewchuk, J. R. "Delaunay Refinement Algorithms for Triangular
//     Mesh Generation". Computational Geometry 22(1-3), 2002, pp. 21-74.

#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/delaunayRefinement/_EncroachedSubsegmentsLevelVisitor.h"

_EncroachedSubsegmentsLevelVisitor::
_EncroachedSubsegmentsLevelVisitor(_BadTrianglesLevel& faces,
                                   _EncroachedSubsegmentsLevelWithClusters& edges,
                                   _NullMeshVisitor& null)
  : facesMesher(faces),
    edgesMesher(edges),
    nullMeshVisitor(null)
{
}

_NullMeshVisitor*
_EncroachedSubsegmentsLevelVisitor::
clone() const
{
  return new _EncroachedSubsegmentsLevelVisitor(*this);
}

void
_EncroachedSubsegmentsLevelVisitor::
beforeConflicts(const Edge& e, const Point&)
{
  const FaceHandle fh = e.first;
  const int edgeIndex = e.second;

  _EncroachedSubsegmentsLevelBase::SplitSubsegment subsegment;
  subsegment.startVertex = fh->vertex(_TriangulationCwCcw2::cw (edgeIndex));
  subsegment.endVertex = fh->vertex(_TriangulationCwCcw2::ccw(edgeIndex));
  subsegment.isRightInDomain = fh->isInDomain();
  subsegment.isLeftInDomain = fh->neighbor(edgeIndex)->isInDomain();
  edgesMesher.setSplitSubsegment(subsegment);
}

void
_EncroachedSubsegmentsLevelVisitor::
beforeInsertion(const Edge&, const Point& p, Zone& z)
{
  const FaceHandle noFace = NULL;
  facesMesher.beforeInsertionImpl(noFace, p, z);
  if(z.locateType == _Triangulation2::VERTEX) {
    zoneFaces = z.faces;
  } else {
    zoneFaces.clear();
  }
}

void
_EncroachedSubsegmentsLevelVisitor::
afterInsertion(const VertexHandle& v)
{
  _ConstrainedMesh& tr = facesMesher.triangulationRefImpl();
  const _EncroachedSubsegmentsLevelBase::SplitSubsegment& subsegment = edgesMesher.getSplitSubsegment();

  int dummy = 0;
  // if we put edgeIndex instead of dummy, Intel C++ does not find
  // a matching function for isEdge
  FaceHandle fh = NULL;

  tr.isEdge(subsegment.startVertex, v, fh, dummy);
  // set fh to the face at the right of [va,v]

  _TriangulationDsFaceCirculator2 fc = tr.incidentFaces(v, fh), fcbegin(fc);
  // circulators are counterclockwise, so we start at the right of
  // [va,v]
  do {
    if( !tr.isInfinite(fc) )
      fc->setInDomain(subsegment.isRightInDomain);
    ++fc;
  } while ( fc->vertex(tr.ccw(fc->index(v))) != subsegment.endVertex );
  // we are now at the left of [va,vb]
  do {
    if( !tr.isInfinite(fc) )
      fc->setInDomain(subsegment.isLeftInDomain);
    ++fc;
  } while ( fc != fcbegin );

  // then let's update bad faces
  if(zoneFaces.isEmpty()) facesMesher.computeNewBadTriangles(v);
  else facesMesher.computeNewBadTriangles(zoneFaces);
}

_BadTrianglesLevelVisitor::
_BadTrianglesLevelVisitor(_BadTrianglesLevel& faces,
                          _EncroachedSubsegmentsLevelWithClusters& edges,
                          _NullMeshVisitor& null)
  : previous(faces, edges, null)
{
}

_NullMeshVisitor*
_BadTrianglesLevelVisitor::
clone() const
{
  return new _BadTrianglesLevelVisitor(*this);
}
