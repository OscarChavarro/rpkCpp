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
insertConstraint(VertexHandle vaRef, VertexHandle vbRef)
{
  // protects against inserting a zero length constraint
  if(vaRef == vbRef){
    return;
  }
  addMultiplicity(vaRef, vbRef, 1);
  insertSubconstraint(vaRef,vbRef);
}

void
_ConstrainedTriangulationPlus2::
insertSegmentConstraint(VertexHandle vaRef, VertexHandle vbRef, int segment)
{
  if(vaRef == vbRef){
    return;
  }
  addSegment(vaRef, vbRef, segment);
  insertSubconstraint(vaRef,vbRef);
}

long
_ConstrainedTriangulationPlus2::
numberOfEnclosingConstraints(VertexHandle vaRef, VertexHandle vbRef) const
{
  return multiplicities.getOrDefault(Subconstraint(vaRef->point(), vbRef->point()), (long)0);
}

int
_ConstrainedTriangulationPlus2::
lowestEnclosingSegment(VertexHandle vaRef, VertexHandle vbRef) const
{
  return lowestSegments.getOrDefault(Subconstraint(vaRef->point(), vbRef->point()), -1);
}

void
_ConstrainedTriangulationPlus2::
addMultiplicity(VertexHandle vaRef, VertexHandle vbRef, long count)
{
  multiplicities.putIfAbsent(Subconstraint(vaRef->point(), vbRef->point()), (long)0) += count;
}

void
_ConstrainedTriangulationPlus2::
addSegment(VertexHandle vaRef, VertexHandle vbRef, int segment)
{
  int& lowest = lowestSegments.putIfAbsent(Subconstraint(vaRef->point(), vbRef->point()), segment);
  if(segment < lowest) {
    lowest = segment;
  }
}

void
_ConstrainedTriangulationPlus2::
splitConstraint(VertexHandle vaRef, VertexHandle vbRef, VertexHandle vcRef)
{
  const Subconstraint whole(vaRef->point(), vbRef->point());
  const int segment = lowestSegments.getOrDefault(whole, -1);
  if(segment >= 0) {
    lowestSegments.remove(whole);
    addSegment(vaRef, vcRef, segment);
    addSegment(vcRef, vbRef, segment);
  }
  const long count = multiplicities.getOrDefault(whole, (long)0);
  if(count == 0) {
    return;
  }
  multiplicities.remove(whole);
  addMultiplicity(vaRef, vcRef, count);
  addMultiplicity(vcRef, vbRef, count);
}

void
_ConstrainedTriangulationPlus2::
insertSubconstraint(VertexHandle vaaRef,
                    VertexHandle vbbRef)
  // insert the subconstraint [vaa vbb]
  // it will eventually be split into several subconstraints
{
  ArrayDeque<VertexPair> stack;
  stack.push(VertexPair(vaaRef,vbbRef));

  while(! stack.isEmpty()){
    const VertexPair constraint = stack.pop();
    vaaRef = constraint.getFirst();
    vbbRef = constraint.getSecond();
    /// ARENA: vertex of the `_CompactContainer` of the triangulation; valid until it is erased.
    VertexHandle viRef = NULL;

    /// ARENA: face of the `_CompactContainer` of the triangulation; valid until it is erased.
    FaceHandle frRef = NULL;
    int i;
    if(includesEdge(vaaRef,vbbRef,viRef,frRef,i)) {
      markConstraint(frRef,i);
      if (viRef != vbbRef)  {
        splitConstraint(vaaRef,vbbRef,viRef);
        stack.push(VertexPair(viRef,vbbRef));
      }
      continue;
    }

    ListFaces intersectedFaces;
    ListEdges conflictBoundaryAb, conflictBoundaryBa;

    BOOLEAN intersection  = findIntersectedFaces(
                                                      vaaRef, vbbRef,
                                                      intersectedFaces,
                                                      conflictBoundaryAb,
                                                      conflictBoundaryBa,
                                                      viRef);

    if ( intersection) {
      if (viRef != vaaRef && viRef != vbbRef) {
        splitConstraint(vaaRef,vbbRef,viRef);
        stack.push(VertexPair(vaaRef,viRef));
        stack.push(VertexPair(viRef,vbbRef));
      }
      else {
        stack.push(VertexPair(vaaRef,vbbRef));
      }

      continue;
    }

    //no intersection
    triangulateHole(intersectedFaces,
                           conflictBoundaryAb,
                           conflictBoundaryBa);

    if (viRef != vbbRef) {
      splitConstraint(vaaRef,vbbRef,viRef);
      stack.push(VertexPair(viRef,vbbRef));
    }
  }
}

_ConstrainedTriangulationPlus2::VertexHandle
_ConstrainedTriangulationPlus2::
insert(const Point& a, FaceHandle startRef)
{
  LocateType lt;
  int li;
  /// ARENA: face of the `_CompactContainer` of the triangulation; valid until it is erased.
  FaceHandle locRef = locate(a, lt, li, startRef);
  return insert(a,lt,locRef,li);
}

_ConstrainedTriangulationPlus2::VertexHandle
_ConstrainedTriangulationPlus2::
insert(const Point& a, LocateType lt, FaceHandle locRef, int li)
{
  /// ARENA: `v1Ref`, `v2Ref`: vertex of the `_CompactContainer` of the triangulation; valid until
  /// it is erased.
  VertexHandle v1Ref = NULL, v2Ref = NULL;
  BOOLEAN insertInConstrainedEdge = FALSE;

  if ( lt == _Triangulation2::EDGE && locRef->isConstrained(li) )
  {
    insertInConstrainedEdge = TRUE;
    v1Ref=locRef->vertex(ccw(li)); //endpoint of the constraint
    v2Ref=locRef->vertex(cw(li)); // endpoint of the constraint
  }

  /// ARENA: vertex of the `_CompactContainer` of the triangulation; valid until it is erased.
  VertexHandle vaRef = _ConstrainedMesh::insert(a,lt,locRef,li);
  if (insertInConstrainedEdge) {
    splitConstraint(v1Ref,v2Ref,vaRef);
  }
  return vaRef;
}

_ConstrainedTriangulationPlus2::VertexHandle
_ConstrainedTriangulationPlus2::
intersect(FaceHandle fRef, int i,
          VertexHandle vaaRef,
          VertexHandle vbbRef)
{
  /// ARENA: `vccRef`, `vddRef`: vertex of the `_CompactContainer` of the triangulation; valid until
  /// it is erased.
  VertexHandle  vccRef = NULL, vddRef = NULL;
  vccRef = fRef->vertex(cw(i));
  vddRef = fRef->vertex(ccw(i));

  const Point& pa = vaaRef->point();
  const Point& pb = vbbRef->point();
  const Point& pc = vccRef->point();
  const Point& pd = vddRef->point();

  /// ARENA: vertex of the `_CompactContainer` of the triangulation; valid until it is erased.
  VertexHandle viRef = _ConstrainedMesh::insertIntersection(
      fRef, i, vaaRef, vbbRef, vccRef, vddRef, pa, pb, pc, pd);

  // vi == vc or vi == vd may happen even if intersection==true
  // due to approximate construction of the intersection
  if (viRef != vccRef && viRef != vddRef) {
    splitConstraint(vccRef,vddRef,viRef);
    insertSubconstraint(vccRef,viRef);
    insertSubconstraint(viRef, vddRef);
  }
  else {
    insertSubconstraint(vccRef,vddRef);
  }
  return viRef;
}
