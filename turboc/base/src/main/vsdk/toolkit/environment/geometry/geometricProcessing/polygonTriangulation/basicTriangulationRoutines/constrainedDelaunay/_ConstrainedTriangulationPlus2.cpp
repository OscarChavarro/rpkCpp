// Copyright (c) 2012  INRIA Sophia-Antipolis (France).
// All rights reserved.
//
// This file is part of CGAL (www.cgal.org).
//
// $URL$
// $Id$
// SPDX-License-Identifier: GPL-3.0-or-later OR LicenseRef-Commercial
//
//
// Author(s)     : Andreas Fabri, Mariette Yvinec
// References:
// [SHEW2015] Shewchuk, J. R. and Brown, B. C. "Fast Segment Insertion and
//     Incremental Construction of Constrained Delaunay Triangulations".
//     Computational Geometry 48(8), 2015, pp. 554-574.

#include "java/util/ArrayDeque.h"
#include "java/util/TreeMap.txx"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/constrainedDelaunay/_ConstrainedTriangulationPlus2.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/planar/_PlanarPredicates.h"

_ConstrainedTriangulationPlus2::Subconstraint::
Subconstraint(const Vector2Dd& p, const Vector2Dd& q)
{
  if(_PlanarPredicates::compareXY(p, q) < 0) {
    first = p;
    second = q;
  }
  else {
    first = q;
    second = p;
  }
}

int
_ConstrainedTriangulationPlus2::Subconstraint::
compareTo(const Subconstraint& other) const
{
  const int order = _PlanarPredicates::compareXY(first, other.first);
  return order != 0 ? order : _PlanarPredicates::compareXY(second, other.second);
}

void
_ConstrainedTriangulationPlus2::
insertConstraint(VertexHandle va, VertexHandle vb)
{
  // protects against inserting a zero length constraint
  if(va == vb){
    return;
  }
  addMultiplicity(va, vb, 1);
  insertSubconstraint(va,vb);
}

void
_ConstrainedTriangulationPlus2::
insertSegmentConstraint(VertexHandle va, VertexHandle vb, int segment)
{
  if(va == vb){
    return;
  }
  addSegment(va, vb, segment);
  insertSubconstraint(va,vb);
}

long
_ConstrainedTriangulationPlus2::
numberOfEnclosingConstraints(VertexHandle va, VertexHandle vb) const
{
  return multiplicities.getOrDefault(Subconstraint(va->point(), vb->point()), (long)0);
}

int
_ConstrainedTriangulationPlus2::
lowestEnclosingSegment(VertexHandle va, VertexHandle vb) const
{
  return lowestSegments.getOrDefault(Subconstraint(va->point(), vb->point()), -1);
}

void
_ConstrainedTriangulationPlus2::
addMultiplicity(VertexHandle va, VertexHandle vb, long count)
{
  multiplicities.putIfAbsent(Subconstraint(va->point(), vb->point()), (long)0) += count;
}

void
_ConstrainedTriangulationPlus2::
addSegment(VertexHandle va, VertexHandle vb, int segment)
{
  int& lowest = lowestSegments.putIfAbsent(Subconstraint(va->point(), vb->point()), segment);
  if(segment < lowest) {
    lowest = segment;
  }
}

void
_ConstrainedTriangulationPlus2::
splitConstraint(VertexHandle va, VertexHandle vb, VertexHandle vc)
{
  const Subconstraint whole(va->point(), vb->point());
  const int segment = lowestSegments.getOrDefault(whole, -1);
  if(segment >= 0) {
    lowestSegments.remove(whole);
    addSegment(va, vc, segment);
    addSegment(vc, vb, segment);
  }
  const long count = multiplicities.getOrDefault(whole, (long)0);
  if(count == 0) {
    return;
  }
  multiplicities.remove(whole);
  addMultiplicity(va, vc, count);
  addMultiplicity(vc, vb, count);
}

void
_ConstrainedTriangulationPlus2::
insertSubconstraint(VertexHandle vaa,
                    VertexHandle vbb)
  // insert the subconstraint [vaa vbb]
  // it will eventually be split into several subconstraints
{
  ArrayDeque<VertexPair> stack;
  stack.push(VertexPair(vaa,vbb));

  while(! stack.isEmpty()){
    const VertexPair constraint = stack.pop();
    vaa = constraint.first;
    vbb = constraint.second;
    VertexHandle vi = NULL;

    FaceHandle fr = NULL;
    int i;
    if(includesEdge(vaa,vbb,vi,fr,i)) {
      markConstraint(fr,i);
      if (vi != vbb)  {
        splitConstraint(vaa,vbb,vi);
        stack.push(VertexPair(vi,vbb));
      }
      continue;
    }

    ListFaces intersectedFaces;
    ListEdges conflictBoundaryAb, conflictBoundaryBa;

    BOOLEAN intersection  = findIntersectedFaces(
                                                      vaa, vbb,
                                                      intersectedFaces,
                                                      conflictBoundaryAb,
                                                      conflictBoundaryBa,
                                                      vi);

    if ( intersection) {
      if (vi != vaa && vi != vbb) {
        splitConstraint(vaa,vbb,vi);
        stack.push(VertexPair(vaa,vi));
        stack.push(VertexPair(vi,vbb));
      }
      else {
        stack.push(VertexPair(vaa,vbb));
      }

      continue;
    }

    //no intersection
    triangulateHole(intersectedFaces,
                           conflictBoundaryAb,
                           conflictBoundaryBa);

    if (vi != vbb) {
      splitConstraint(vaa,vbb,vi);
      stack.push(VertexPair(vi,vbb));
    }
  }
}

_ConstrainedTriangulationPlus2::VertexHandle
_ConstrainedTriangulationPlus2::
insert(const Point& a, FaceHandle start)
{
  LocateType lt;
  int li;
  FaceHandle loc = locate(a, lt, li, start);
  return insert(a,lt,loc,li);
}

_ConstrainedTriangulationPlus2::VertexHandle
_ConstrainedTriangulationPlus2::
insert(const Point& a, LocateType lt, FaceHandle loc, int li)
{
  VertexHandle v1 = NULL, v2 = NULL;
  BOOLEAN insertInConstrainedEdge = FALSE;

  if ( lt == _Triangulation2::EDGE && loc->isConstrained(li) )
  {
    insertInConstrainedEdge = TRUE;
    v1=loc->vertex(ccw(li)); //endpoint of the constraint
    v2=loc->vertex(cw(li)); // endpoint of the constraint
  }

  VertexHandle va = _ConstrainedMesh::insert(a,lt,loc,li);
  if (insertInConstrainedEdge) {
    splitConstraint(v1,v2,va);
  }
  return va;
}

_ConstrainedTriangulationPlus2::VertexHandle
_ConstrainedTriangulationPlus2::
intersect(FaceHandle f, int i,
          VertexHandle vaa,
          VertexHandle vbb)
{
  VertexHandle  vcc = NULL, vdd = NULL;
  vcc = f->vertex(cw(i));
  vdd = f->vertex(ccw(i));

  const Point& pa = vaa->point();
  const Point& pb = vbb->point();
  const Point& pc = vcc->point();
  const Point& pd = vdd->point();

  VertexHandle vi = _ConstrainedMesh::insertIntersection(
      f, i, vaa, vbb, vcc, vdd, pa, pb, pc, pd);

  // vi == vc or vi == vd may happen even if intersection==true
  // due to approximate construction of the intersection
  if (vi != vcc && vi != vdd) {
    splitConstraint(vcc,vdd,vi);
    insertSubconstraint(vcc,vi);
    insertSubconstraint(vi, vdd);
  }
  else {
    insertSubconstraint(vcc,vdd);
  }
  return vi;
}
