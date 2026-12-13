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

#ifndef CGAL_CONSTRAINED_TRIANGULATION_PLUS_2_H
#define CGAL_CONSTRAINED_TRIANGULATION_PLUS_2_H

#include "java/util/ArrayDeque.h"
#include "java/util/TreeMap.txx"
#include "java/util/HashMap.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/planar/_PlanarPredicates.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/constrainedDelaunay/_ConstrainedTriangulation2.h"

/**
 * Constrained triangulation that remembers how many of the inserted constraints cover each
 * constrained edge. It is not in an article. The insertion of the constraints is the one of
 * `_ConstrainedTriangulation2::insertConstraint`, that follows section [SHEW2015].3, and it keeps
 * the count when a constraint is divided.
 *
 * Segments, inserted with `insertSegmentConstraint`, are not counted: each constrained edge
 * remembers the lowest segment that covers it, if any. It is the role of the constraint ids of
 * CGAL's `Constrained_triangulation_plus_2`, reduced to what the triangulators need.
 */
template < class Tr_>
class _ConstrainedTriangulationPlus2
  : public Tr_
{
private:
  using Tr = Tr_;

  // Constrained edge, regardless of its orientation. There is at most one
  // vertex at each position.
  class Subconstraint {
  public:
    double firstX;
    double firstY;
    double secondX;
    double secondY;

    Subconstraint(const Vector2Dd& p, const Vector2Dd& q)
      : firstX(0), firstY(0), secondX(0), secondY(0)
    {
      const bool forward = _PlanarPredicates::compareXY(p, q) < 0;
      const Vector2Dd& first = forward ? p : q;
      const Vector2Dd& second = forward ? q : p;
      // HashMap hashes the key bytes: canonicalize signed zero.
      firstX = first.x == 0 ? 0 : first.x;
      firstY = first.y == 0 ? 0 : first.y;
      secondX = second.x == 0 ? 0 : second.x;
      secondY = second.y == 0 ? 0 : second.y;
    }

    bool operator==(const Subconstraint& other) const {
      return firstX == other.firstX && firstY == other.firstY &&
        secondX == other.secondX && secondY == other.secondY;
    }
  };

  // Number of constraints that cover each subconstraint.
  java::HashMap<Subconstraint, long> multiplicities;

  // Lowest segment that covers each subconstraint, if one does.
  java::HashMap<Subconstraint, int> lowestSegments;

public:
  // type aliases (aka type defs)
  using Triangulation = Tr;

  using typename Triangulation::VertexHandle;
  using typename Triangulation::FaceHandle;
  using typename Triangulation::LocateType;
  using typename Triangulation::ListEdges;
  using typename Triangulation::ListFaces;
  using typename Triangulation::VertexPair;
  using typename Triangulation::Point;

  using Triangulation::cw;
  using Triangulation::ccw;

  _ConstrainedTriangulationPlus2() { }

  ~_ConstrainedTriangulationPlus2() override {}

  // INSERTION
  VertexHandle insert(const Point& a,
                      FaceHandle start = FaceHandle() );
  VertexHandle insert(const Point& p,
                      LocateType lt,
                      FaceHandle loc, int li );

  void insertConstraint(VertexHandle va, VertexHandle vb)
  {
    // protects against inserting a zero length constraint
    if(va == vb){
      return;
    }
    addMultiplicity(va, vb, 1);
    insertSubconstraint(va,vb);
  }

  // Inserts the segment [va, vb] without counting it, and remembers its index.
  void insertSegmentConstraint(VertexHandle va, VertexHandle vb, int segment)
  {
    if(va == vb){
      return;
    }
    addSegment(va, vb, segment);
    insertSubconstraint(va,vb);
  }

  VertexHandle intersect(FaceHandle f, int i,
                         VertexHandle vaa,
                         VertexHandle vbb) override;

  // Number of constraints that cover the constrained edge [va, vb].
  long numberOfEnclosingConstraints(VertexHandle va, VertexHandle vb) const
  {
    return multiplicities.getOrDefault(Subconstraint(va->point(), vb->point()), 0);
  }

  // Lowest segment that covers the constrained edge [va, vb], or -1.
  int lowestEnclosingSegment(VertexHandle va, VertexHandle vb) const
  {
    return lowestSegments.getOrDefault(Subconstraint(va->point(), vb->point()), -1);
  }

protected:
  void insertSubconstraint(VertexHandle vaa, VertexHandle vbb);

private:
  void addMultiplicity(VertexHandle va, VertexHandle vb, long count)
  {
    const Subconstraint key(va->point(), vb->point());
    long* value = multiplicities.get(key);
    if(value) *value += count;
    else multiplicities.put(key, count);
  }

  void addSegment(VertexHandle va, VertexHandle vb, int segment)
  {
    const Subconstraint key(va->point(), vb->point());
    int* lowest = lowestSegments.get(key);
    if(!lowest) lowestSegments.put(key, segment);
    else if(segment < *lowest) *lowest = segment;
  }

  // Replaces the subconstraint [va, vb], if there is one, by [va, vc] and [vc, vb].
  void splitConstraint(VertexHandle va, VertexHandle vb, VertexHandle vc)
  {
    const Subconstraint whole(va->point(), vb->point());
    const int segment = lowestSegments.getOrDefault(whole, -1);
    if(segment >= 0) {
      lowestSegments.remove(whole);
      addSegment(va, vc, segment);
      addSegment(vc, vb, segment);
    }
    const long count = multiplicities.getOrDefault(whole, 0);
    if(count == 0) {
      return;
    }
    multiplicities.remove(whole);
    addMultiplicity(va, vc, count);
    addMultiplicity(vc, vb, count);
  }
};

template < class Tr >
void
_ConstrainedTriangulationPlus2<Tr>::
insertSubconstraint(VertexHandle vaa,
                    VertexHandle vbb)
  // insert the subconstraint [vaa vbb]
  // it will eventually be split into several subconstraints
{
  java::ArrayDeque<VertexPair> stack;
  stack.push(VertexPair(vaa,vbb));

  while(! stack.isEmpty()){
    const VertexPair constraint = stack.pop();
    vaa = constraint.first;
    vbb = constraint.second;
    VertexHandle vi;

    FaceHandle fr;
    int i;
    if(this->includesEdge(vaa,vbb,vi,fr,i)) {
      this->markConstraint(fr,i);
      if (vi != vbb)  {
        splitConstraint(vaa,vbb,vi);
        stack.push(VertexPair(vi,vbb));
      }
      continue;
    }

    ListFaces intersectedFaces;
    ListEdges conflictBoundaryAb, conflictBoundaryBa;

    bool intersection  = this->findIntersectedFaces(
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
    this->triangulateHole(intersectedFaces,
                           conflictBoundaryAb,
                           conflictBoundaryBa);

    if (vi != vbb) {
      splitConstraint(vaa,vbb,vi);
      stack.push(VertexPair(vi,vbb));
    }
  }
}

template < class Tr >
inline
typename _ConstrainedTriangulationPlus2<Tr>::VertexHandle
_ConstrainedTriangulationPlus2<Tr>::
insert(const Point& a, FaceHandle start)
{
  LocateType lt;
  int li;
  FaceHandle loc = this->locate(a, lt, li, start);
  return insert(a,lt,loc,li);
}

template < class Tr>
typename _ConstrainedTriangulationPlus2<Tr>::VertexHandle
_ConstrainedTriangulationPlus2<Tr>::
insert(const Point& a, LocateType lt, FaceHandle loc, int li)
{
  VertexHandle v1, v2;
  bool insertInConstrainedEdge = false;

  if ( lt == Triangulation::EDGE && loc->isConstrained(li) )
  {
    insertInConstrainedEdge = true;
    v1=loc->vertex(ccw(li)); //endpoint of the constraint
    v2=loc->vertex(cw(li)); // endpoint of the constraint
  }

  VertexHandle va = Triangulation::insert(a,lt,loc,li);
  if (insertInConstrainedEdge) {
    splitConstraint(v1,v2,va);
  }
  return va;
}

template <class Tr>
typename _ConstrainedTriangulationPlus2<Tr>::VertexHandle
_ConstrainedTriangulationPlus2<Tr>::
intersect(FaceHandle f, int i,
          VertexHandle vaa,
          VertexHandle vbb)
{
  VertexHandle  vcc, vdd;
  vcc = f->vertex(cw(i));
  vdd = f->vertex(ccw(i));

  const Point& pa = vaa->point();
  const Point& pb = vbb->point();
  const Point& pc = vcc->point();
  const Point& pd = vdd->point();

  VertexHandle vi = Triangulation::insertIntersection(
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

#endif //CGAL_CONSTRAINED_TRIANGULATION_PLUS_2_H
