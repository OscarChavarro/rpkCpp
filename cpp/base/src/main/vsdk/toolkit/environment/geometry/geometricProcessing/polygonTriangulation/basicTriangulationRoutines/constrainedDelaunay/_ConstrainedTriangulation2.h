// Copyright (c) 1997  INRIA Sophia-Antipolis (France).
// All rights reserved.
//
// This file is part of CGAL (www.cgal.org).
//
// $URL$
// $Id$
// SPDX-License-Identifier: GPL-3.0-or-later OR LicenseRef-Commercial
//
//
// Author(s)     : Mariette Yvinec, Jean-Daniel Boissonnat

// References:
// [BOIS2002] Boissonnat, J.-D. et al. "Triangulations in CGAL". Computational
//     Geometry 22(1-3), 2002, pp. 5-19.
// [LEE1986] Lee, D. T. and Lin, A. K. "Generalized Delaunay Triangulation for
//     Planar Graphs". Discrete & Computational Geometry 1, 1986, pp. 201-217.
// [SHEW2015] Shewchuk, J. R. and Brown, B. C. "Fast Segment Insertion and
//     Incremental Construction of Constrained Delaunay Triangulations".
//     Computational Geometry 48(8), 2015, pp. 554-574.

#ifndef CGAL_CONSTRAINED_TRIANGULATION_2_H
#define CGAL_CONSTRAINED_TRIANGULATION_2_H

#include "java/util/ArrayDeque.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/constrainedDelaunay/_Triangulation2.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/constrainedDelaunay/_ConstrainedTriangulationFaceBase2.h"

/**
 * Point where the segments cross each other. It is an end of the segments when it is as close to it
 * as the rounding errors. It is not in the articles, that do not allow segments that cross.
 */
inline bool
intersection(const Vector2Dd& pa,
             const Vector2Dd& pb,
             const Vector2Dd& pc,
             const Vector2Dd& pd,
             Vector2Dd& pi)
{
  if(!_PlanarConstructions::intersect(_PlanarSegment(pa, pb), _PlanarSegment(pc, pd), pi)) {
    return false;
  }
  if(pi == pa || pi == pb || pi == pc || pi == pd) {
    return true;
  }

  _PlanarBox box(pi);
  box.dilate(4);
  if(box.contains(pa)) pi = pa;
  if(box.contains(pb)) pi = pb;
  if(box.contains(pc)) pi = pc;
  if(box.contains(pd)) pi = pd;
  return true;
}

/** Index of the end that is the closest one to the other segment. */
inline int
limitIntersection(const Vector2Dd& pa,
                  const Vector2Dd& pb,
                  const Vector2Dd& pc,
                  const Vector2Dd& pd)
{
  const _PlanarLine l1(pa, pb);
  const _PlanarLine l2(pc, pd);
  int i = 0;
  double dx = _PlanarConstructions::squaredDistance(pa, l2);
  const double db = _PlanarConstructions::squaredDistance(pb, l2);
  const double dc = _PlanarConstructions::squaredDistance(pc, l1);
  const double dd = _PlanarConstructions::squaredDistance(pd, l1);
  if ( db < dx  ) { dx = db; i = 1;}
  if ( dc < dx  ) { dx = dc; i = 2;}
  if ( dd < dx  ) { i = 3;}
  return i;
}

/**
 * Constrained triangulation, as described in section [BOIS2002].2.1: some of its edges, the
 * constraints, are part of the input. They are only divided when a vertex is inserted on them, or
 * when they cross each other.
 *
 * The status of an edge is stored in its two faces (section [BOIS2002].3), so most of the methods
 * of this class extend the ones of `_Triangulation2` to keep both copies.
 *
 * The constraints are inserted one by one, as described in sections [SHEW2015].1 and [SHEW2015].3
 * (see `insertConstraint`). The result is any triangulation with those edges, that is, a
 * triangulation T(G) of a planar straight-line graph G, from definition 1 of section [LEE1986].2.
 * The subclass `_ConstrainedDelaunayTriangulation2` makes it the generalized Delaunay one, from
 * definition 2 of the same section.
 */
template < class Tds >
class _ConstrainedTriangulation2
  : public _Triangulation2<Tds>
{
public:
  typedef _Triangulation2<Tds> Triangulation;
  typedef _ConstrainedTriangulation2<Tds> ConstrainedTriangulation;

  typedef typename Triangulation::Edge Edge;
  typedef typename Triangulation::VertexHandle VertexHandle;
  typedef typename Triangulation::FaceHandle FaceHandle;
  typedef typename Triangulation::LocateType LocateType;
  typedef typename Triangulation::FiniteEdgesIterator FiniteEdgesIterator;
  typedef typename Triangulation::FaceCirculator FaceCirculator;
  typedef typename Triangulation::EdgeCirculator EdgeCirculator;
  typedef typename Triangulation::LineFaceCirculator LineFaceCirculator;

  using Triangulation::numberOfVertices;
  using Triangulation::cw;
  using Triangulation::ccw;
  using Triangulation::dimension;
  using Triangulation::finiteEdgesBegin;
  using Triangulation::finiteEdgesEnd;
  using Triangulation::incidentEdges;
  using Triangulation::testDimDown;
  using Triangulation::deleteVertex;
  using Triangulation::deleteFace;
  using Triangulation::createFace;
  using Triangulation::incidentFaces;
  using Triangulation::locate;
  using Triangulation::includesEdge;
  using Triangulation::removeFirst;
  using Triangulation::removeSecond;
  using Triangulation::mirrorIndex;
  using Triangulation::mirrorEdge;
  using Triangulation::orientation;

  typedef typename Triangulation::Point      Point;
  typedef java::ArrayList<Edge>              ListEdges;
  typedef java::ArrayList<FaceHandle>       ListFaces;
  typedef _HandlePair<VertexHandle, VertexHandle>   VertexPair;

  _ConstrainedTriangulation2() { }

  //TODO Is that destructor correct ?
  virtual ~_ConstrainedTriangulation2() {}

  // INSERTION
  VertexHandle insert(const Point& p,
                      FaceHandle start = FaceHandle() );
  VertexHandle insert(const Point& p,
                      LocateType lt,
                      FaceHandle loc,
                      int li );

  void insertConstraint(VertexHandle va, VertexHandle  vb);

  void remove(VertexHandle  v);
  void removeConstrainedEdge(FaceHandle f, int i);

  // QUERY
  bool isConstrained(Edge e) const;
  bool areThereIncidentConstraints(VertexHandle v) const;

protected:
  virtual VertexHandle virtualInsert(const Point& a,
                                     FaceHandle start = FaceHandle());
  virtual VertexHandle virtualInsert(const Point& a,
                                     LocateType lt,
                                     FaceHandle loc,
                                     int li );
  void updateConstraintsIncident(VertexHandle va,
                                 VertexHandle c1,
                                 VertexHandle c2);
  void clearConstraintsIncident(VertexHandle va);
  void updateConstraintsOpposite(VertexHandle va);
  void updateConstraints(const ListEdges &hole);

  void markConstraint(FaceHandle fr, int i);

  virtual VertexHandle intersect(FaceHandle f, int i,
                                 VertexHandle vaa,
                                 VertexHandle vbb);

  VertexHandle insertIntersection(FaceHandle f, int i,
                                  VertexHandle vaa,
                                  VertexHandle vbb,
                                  VertexHandle vcc,
                                  VertexHandle vdd,
                                  const Point& pa,
                                  const Point& pb,
                                  const Point& pc,
                                  const Point& pd);

public:
// made public for Laurent  to find out deleted faces
// when inserting a constraint with most probably
// no intersection
  bool findIntersectedFaces(VertexHandle va,
                            VertexHandle vb,
                            ListFaces & intersectedFaces,
                            ListEdges & listAb,
                            ListEdges & listBa,
                            VertexHandle& vi);
protected:
  virtual void triangulateHole(ListFaces& intersectedFaces,
                               ListEdges& conflictBoundaryAb,
                               ListEdges& conflictBoundaryBa);

  void triangulateHole(ListFaces& intersectedFaces,
                       ListEdges& conflictBoundaryAb,
                       ListEdges& conflictBoundaryBa,
                       ListEdges& newEdges);

  void triangulateHalfHole(ListEdges & listEdges,
                           ListEdges & newEdges);

  void remove1D(VertexHandle v);

public:

  VertexHandle starHole(const Point& p,
                        const ListEdges& boundary,
                        const ListFaces& reusable)
{
    VertexHandle v = Triangulation::starHole(p, boundary, reusable);
    // restore constraint status for new faces.
    int vindex;
    FaceHandle fh;
    int ih;
    FaceCirculator fc = incidentFaces(v), done(fc);
    do {
      vindex = fc->index(v);
      fc->setConstraint(cw(vindex), false);
      fc->setConstraint(ccw(vindex), false);
      fh = fc->neighbor(vindex);
      ih = mirrorIndex(fc,vindex);
      fc->setConstraint(vindex, fh->isConstrained(ih));
    } while (++fc != done);
    return v;
}
};

template < class Tds >
inline
typename _ConstrainedTriangulation2<Tds>::VertexHandle
_ConstrainedTriangulation2<Tds>::
virtualInsert(const Point& a, FaceHandle start)
// virtual version of insert
{
  return insert(a,start);
}

template < class Tds >
inline
typename _ConstrainedTriangulation2<Tds>::VertexHandle
_ConstrainedTriangulation2<Tds>::
virtualInsert(const Point& a,
              LocateType lt,
              FaceHandle loc,
              int li )
// virtual version of insert
{
  return insert(a,lt,loc,li);
}

template < class Tds >
inline
typename _ConstrainedTriangulation2<Tds>::VertexHandle
_ConstrainedTriangulation2<Tds>::
insert(const Point& a, FaceHandle start)
// inserts point a
// in addition to what is done for non constrained triangulations
// constrained edges are updated
{
  FaceHandle loc;
  int li;
  LocateType lt;
  loc = locate(a, lt, li, start);
  return ConstrainedTriangulation::insert(a,lt,loc,li);
}

template < class Tds >
typename _ConstrainedTriangulation2<Tds>::VertexHandle
_ConstrainedTriangulation2<Tds>::
insert(const Point& a, LocateType lt, FaceHandle loc, int li)
// insert a point p, whose localization is known (lt, f, i)
// in addition to what is done for non constrained triangulations
// constrained edges are updated
{
  VertexHandle va;
  VertexHandle v1, v2;
  bool insertInConstrainedEdge = false;

  java::ArrayList<VertexPair> constrainedEdges;
  bool oneDimensional = false;
  if(dimension() == 1){
    oneDimensional = true;
    for(FiniteEdgesIterator it = finiteEdgesBegin();
        it != finiteEdgesEnd();
        ++it){
      if(isConstrained(*it)){
        constrainedEdges.add(VertexPair(it->first->vertex(cw(it->second)),
                                         it->first->vertex(ccw(it->second))));
      }
    }
  }
  if ( lt == Triangulation::EDGE && loc->isConstrained(li) )
  {
    insertInConstrainedEdge = true;
    v1=loc->vertex(ccw(li)); //endpoint of the constraint
    v2=loc->vertex(cw(li)); // endpoint of the constraint
  }

  va = Triangulation::insert(a,lt,loc,li);

  if(oneDimensional && (dimension() == 2)){
    for(long k = 0; k < constrainedEdges.size(); ++k){
      const VertexPair& vp = constrainedEdges.get(k);
      FaceHandle fh;
      int i;
      if(this->isEdge(vp.first, vp.second, fh,i)){
        fh->setConstraint(i,true);
        const Edge mirrored = mirrorEdge(Edge(fh,i));
        mirrored.first->setConstraint(mirrored.second,true);
      }
    }
  }

  if (insertInConstrainedEdge)
    updateConstraintsIncident(va, v1,v2);
  else if(lt != Triangulation::VERTEX)
    clearConstraintsIncident(va);

  if (dimension() == 2)
    updateConstraintsOpposite(va);

  return va;
}

/**
 * Insertion of a constraint between two vertices, with the steps of section [SHEW2015].3:
 * - If the segment is already an edge, it is only marked (`includesEdge`, `markConstraint`).
 * - Otherwise, the triangles that it crosses are found (`findIntersectedFaces`), and they are
 *   replaced by a triangulation of the two cavities that remain at its sides
 *   (`triangulateHole`).
 *
 * The article requires that the relative interior of the segment does not have any other vertex or
 * constraint. With respect to it, current implementation divides the segment at each vertex that
 * is on it, and divides it and the other constraint at the point where they cross each other
 * (`intersect`). The parts that have not been inserted yet are kept in `stack`.
 */
template < class Tds >
inline void
_ConstrainedTriangulation2<Tds>::
insertConstraint(VertexHandle  vaa, VertexHandle vbb)
// forces the constraint [va,vb]
// [va,vb] will eventually be split into several edges
// if a vertex vc of t lies on segment ab
// or if ab intersect some constrained edges
{
  if(vaa == vbb){
    return;
  }
  java::ArrayDeque<VertexPair> stack;
  stack.push(VertexPair(vaa,vbb));

  while(! stack.isEmpty()){
    const VertexPair constraint = stack.pop();
    vaa = constraint.first;
    vbb = constraint.second;
    VertexHandle vi;

    FaceHandle fr;
    int i;
    if(includesEdge(vaa,vbb,vi,fr,i))
    {
      markConstraint(fr,i);
      if (vi != vbb)  {
        stack.push(VertexPair(vi,vbb));
      }
      continue;
    }

    ListFaces intersectedFaces;
    ListEdges conflictBoundaryAb, conflictBoundaryBa;
    bool intersection  = findIntersectedFaces( vaa, vbb,
                                                 intersectedFaces,
                                                 conflictBoundaryAb,
                                                 conflictBoundaryBa,
                                                 vi);
    if ( intersection) {
      if (vi != vaa && vi != vbb) {
        stack.push(VertexPair(vaa,vi));
        stack.push(VertexPair(vi,vbb));
      }
      else{
        stack.push(VertexPair(vaa,vbb));
      }
      continue;
    }

    //no intersection
    triangulateHole(intersectedFaces,
                    conflictBoundaryAb,
                    conflictBoundaryBa);

    if (vi != vbb) {
      stack.push(VertexPair(vi,vbb));
    }
  }
}

/**
 * Finds the triangles that a segment crosses, and the boundaries of the cavities that they leave.
 * Following section [SHEW2015].3, the first one is located by turning around an end of the segment,
 * and the others with a walk along it, whose cost is linear in their number.
 *
 * `intersectedFaces` are the deleted triangles, and `listAb` and `listBa` are the boundaries of
 * the two cavities P and P̂ (figure [SHEW2015].3) without the segment.
 *
 * With respect to the article, that turns around the end with the lesser degree (section
 * [SHEW2015].8), here it is always done around `vaa`, in the constructor of
 * `_TriangulationLineFaceCirculator2`. The walk also stops at the first constraint that it finds.
 */
template < class Tds >
bool
_ConstrainedTriangulation2<Tds>::
findIntersectedFaces(VertexHandle vaa,
                     VertexHandle vbb,
                     ListFaces & intersectedFaces,
                     ListEdges & listAb,
                     ListEdges & listBa,
                     VertexHandle & vi)
  // vi is set to the first vertex of the triangulation on [vaa,vbb].
  // Return true if an intersection with a constrained edge is
  // encountered, false otherwise
  // When false :
  // intersectedFaces contains the list if faces intersected by [va,vi]
  // listAb and listBa represents the boundary of the union
  // of the intersected faces oriented cw
  // listAb consists of the edges from vaa to vi (i.e. on the left of a->b)
  // listBa    "         "        from vi to vaa (i.e. on the right of a->b)
{
  const Point& aa = vaa->point();
  const Point& bb = vbb->point();
  LineFaceCirculator currentFace=LineFaceCirculator(vaa, this, bb);
  int ind=currentFace->index(vaa);

  // to deal with the case where the first crossed edge
  // is constrained

  if(currentFace->isConstrained(ind)) {
    vi=intersect(currentFace, ind, vaa, vbb);
    return true;
  }

  FaceHandle lf= currentFace->neighbor(ccw(ind));
  FaceHandle rf= currentFace->neighbor(cw(ind));
  _Orientation orient;
  FaceHandle previousFace;
  VertexHandle currentVertex;

  listAb.add(Edge(lf, lf->index(currentFace)));
  listBa.add(Edge(rf, rf->index(currentFace)));
  intersectedFaces.add(currentFace);

  // initcd
  previousFace=currentFace;
  ++currentFace;
  ind=currentFace->index(previousFace);
  currentVertex=currentFace->vertex(ind);

  // loop over triangles intersected by ab
  bool done = false;
  while (currentVertex != vbb && !done)  {
    orient = orientation(aa,bb,currentVertex->point());
    int i1, i2;
    switch (orient) {
    case COLLINEAR :
      done = true; // currentVertex is the new endpoint
      break;
    case LEFT_TURN :
    case RIGHT_TURN :
      if (orient == LEFT_TURN) {
        i1 = ccw(ind) ; //index of second intersected edge of currentFace
        i2 = cw(ind); //index of non intersected edge of currentFace
      }
      else {
        i1 = cw(ind) ; //index of second intersected edge of currentFace
        i2 = ccw(ind); //index of non intersected edge of currentFace
      }
      if(currentFace->isConstrained(i1)) {
        vi = intersect(currentFace, i1, vaa,vbb);
        return true;
      }
      else {
        lf= currentFace->neighbor(i2);
        intersectedFaces.add(currentFace);
        if (orient == LEFT_TURN)
          listAb.add(Edge(lf, lf->index(currentFace)));
        else // orient == RIGHT_TURN
          listBa.add(Edge(lf, lf->index(currentFace)));
        previousFace=currentFace;
        ++currentFace;
        ind=currentFace->index(previousFace);
        currentVertex=currentFace->vertex(ind);
      }
      break;
    }
  }

  // last triangle
  vi = currentVertex;
  intersectedFaces.add(currentFace);
  lf= currentFace->neighbor(cw(ind));
  listAb.add(Edge(lf, lf->index(currentFace)));
  rf= currentFace->neighbor(ccw(ind));
  listBa.add(Edge(rf, rf->index(currentFace)));

  // from vi to vaa
  for (long first = 0, last = listBa.size() - 1; first < last; ++first, --last) {
    const Edge edge = listBa.get(first);
    listBa.set(first, listBa.get(last));
    listBa.set(last, edge);
  }
  return false;
}

/**
 * Inserts the vertex where the segment ab crosses the constraint cd, which is the edge (f,i). The
 * position of the intersection is rounded, so it may be outside of the two faces of the edge, and
 * then inserting it would invert some of them. In that case, the closest position that can be
 * represented is used, or else one of the ends of cd.
 *
 * It is a treatment of the rounding errors that is CGAL's own. The articles do not need it because
 * they do not allow constraints that cross.
 */
template < class Tds >
typename _ConstrainedTriangulation2<Tds>::VertexHandle
_ConstrainedTriangulation2<Tds>::
insertIntersection(FaceHandle f, int i,
                   VertexHandle vaa,
                   VertexHandle vbb,
                   VertexHandle vcc,
                   VertexHandle vdd,
                   const Point& pa,
                   const Point& pb,
                   const Point& pc,
                   const Point& pd)
{
  Point pi;
  bool ok = intersection(pa, pb, pc, pd, pi);

  auto intersectionNotInTheTwoTriangles = [&](const Point& pi) {
    if(orientation(pc,pd,pi) == RIGHT_TURN) {
      // check if `pi` is in the triangle (pc, pd, p0)
      const Point& p0 = f->vertex(i)->point();
      if(orientation(p0, pc, pi) == LEFT_TURN || orientation(pd, p0, pi) == LEFT_TURN) {
        return true;
      }
    } else {
      // orientation(pd, pc, pi) != LEFT_TURN
      const auto edge = mirrorEdge({f, i});
      // check if `pi` is in the triangle (pd, pc, p1)
      const Point& p1 = edge.first->vertex(edge.second)->point();
      if(orientation(pc, p1, pi) == LEFT_TURN || orientation(p1, pd, pi) == LEFT_TURN) {
        return true;
      }
    }
    return false;
  };

  VertexHandle vi;
  if ( !ok ) {  //intersection detected but not computed
    int intIndex = limitIntersection(pa, pb, pc, pd);
    switch(intIndex){
    case 0 : vi = vaa; break;
    case 1 : vi = vbb; break;
    case 2 : vi = vcc; break;
    case 3 : vi = vdd; break;
    }
    if(vi == vaa || vi == vbb) {
      removeConstrainedEdge(f, i);
    }
  }
  else{ //intersection computed
    if(intersectionNotInTheTwoTriangles(pi))
    {
      // now compute the exact intersection point
      pi = _PlanarConstructions::closestToCrossing(_PlanarSegment(pa, pb),
                                                  _PlanarSegment(pc, pd));
      if (intersectionNotInTheTwoTriangles(pi)) {
        // If the most-exact intersection point is not in the union of the two
        // triangles, then snap to `pc` or `pd`...
        if(_PlanarPredicates::compareDistance(pi, pc, pd) < 0) {
          vi = vcc;
        } else {
          vi = vdd;
        }
      }
    }
    if(vi != vcc && vi != vdd) {
      removeConstrainedEdge(f, i);
      vi = virtualInsert(pi, f);
    }
  }
  return vi;
}

/** Replaces a constraint by its two parts, at each side of the segment that crosses it. */
template < class Tds >
typename _ConstrainedTriangulation2<Tds>::VertexHandle
_ConstrainedTriangulation2<Tds>::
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

  VertexHandle vi = insertIntersection(f, i, vaa, vbb, vcc, vdd, pa, pb, pc, pd);

  // vi == vc or vi == vd may happen even if intersection==true
  // due to approximate construction of the intersection
  if (vi != vcc && vi != vdd) {
    insertConstraint(vcc,vi);
    insertConstraint(vi, vdd);
  }
  else {
    insertConstraint(vcc,vdd);
  }
  return vi;
}

template < class Tds >
void
_ConstrainedTriangulation2<Tds>::
updateConstraintsIncident(VertexHandle va,
                          VertexHandle c1,
                          VertexHandle c2)
  // update status of edges incident to a
  // after insertion in the  constrained edge c1c2
{
  if (dimension() == 0) return;
  if (dimension()== 1) {
    EdgeCirculator ec=incidentEdges(va), done(ec);
    do {
      ((*ec).first)->setConstraint(2,true);
    }while (++ec != done);
  }
  else{
    //dimension() ==2
    int cwi, ccwi, indf;
    FaceCirculator fc=incidentFaces(va), done(fc);
    do {
      indf = fc->index(va);
      cwi=cw(indf);
      ccwi=ccw(indf);
      if ((fc->vertex(cwi) == c1)||(fc->vertex(cwi) == c2)) {
          fc->setConstraint(ccwi,true);
          fc->setConstraint(cwi,false);
        }
        else {
          fc->setConstraint(ccwi,false);
          fc->setConstraint(cwi,true);
        }
        ++fc;
      } while (fc != done);
  }
}

template < class Tds >
void
_ConstrainedTriangulation2<Tds>::
clearConstraintsIncident(VertexHandle va)
// make the edges incident to a newly created vertex unconstrained
{
 EdgeCirculator ec=incidentEdges(va), done(ec);
 FaceHandle f;
 int indf;
  if ( ec != nullptr){
    do {
      f = (*ec).first ;
      indf = (*ec).second;
      f->setConstraint(indf,false);
      if (dimension() == 2) {
        f->neighbor(indf)->setConstraint(mirrorIndex(f,indf),false);
      }
    } while (++ec != done);
  }
  return;
}

template < class Tds >
void
_ConstrainedTriangulation2<Tds>::
updateConstraintsOpposite(VertexHandle va)
  // update status of edges opposite to a
  // after insertion of a
{
  FaceHandle f=va->face(), start=f;
  int indf;
  do {
    indf = f->index(va);
    if (f->neighbor(indf)->isConstrained(mirrorIndex(f,indf)) ) {
      f->setConstraint(indf,true);
    }
    else {
      f->setConstraint(indf,false);
    }
    f= f->neighbor(ccw(indf)); // turns ccw around va
  } while (f != start);
  return;
}

template < class Tds >
void
_ConstrainedTriangulation2<Tds>::
updateConstraints( const ListEdges &hole)
{
  for (long k = 0; k < hole.size(); ++k) {
    const FaceHandle f = hole.get(k).first;
    const int i = hole.get(k).second;
    if ( f->isConstrained(i) )
      (f->neighbor(i))->setConstraint(mirrorIndex(f,i),true);
    else (f->neighbor(i))->setConstraint(mirrorIndex(f,i),false);
  }
}

template < class Tds >
inline void
_ConstrainedTriangulation2<Tds>::
markConstraint(FaceHandle fr, int i)
{
  if (dimension()==1) fr->setConstraint(2, true);
  else{
    fr->setConstraint(i,true);
    fr->neighbor(i)->setConstraint(mirrorIndex(fr,i),true);
  }
  return;
}

template < class Tds >
inline void
_ConstrainedTriangulation2<Tds>::
triangulateHole(ListFaces& intersectedFaces,
                ListEdges& conflictBoundaryAb,
                ListEdges& conflictBoundaryBa)
{
  ListEdges newEdges;
  triangulateHole(intersectedFaces,
                  conflictBoundaryAb,
                  conflictBoundaryBa,
                  newEdges);
}

/**
 * Triangulates the two cavities P and P̂ at the sides of a new constraint, and then joins them
 * through it, as described in section [SHEW2015].3.
 */
template < class Tds >
void
_ConstrainedTriangulation2<Tds>::
triangulateHole(ListFaces& intersectedFaces,
                ListEdges& conflictBoundaryAb,
                ListEdges& conflictBoundaryBa,
                ListEdges& newEdges)
  // triangulate the hole limited by conflictBoundaryAb
  // and conflictBoundaryBa
  // insert the new edges in new-edges
  // delete the faces of intersectedFaces
{
  if ( !conflictBoundaryAb.isEmpty() ) {
    triangulateHalfHole(conflictBoundaryAb, newEdges);
    triangulateHalfHole(conflictBoundaryBa, newEdges);

    // the two faces that share edge ab are neighbors
    // their common edge ab is a constraint
    FaceHandle fr,fl;
    fl=conflictBoundaryAb.get(0).first;
    fr=conflictBoundaryBa.get(0).first;
    fl->setNeighbor(2, fr);
    fr->setNeighbor(2, fl);
    fl->setConstraint(2, true);
    fr->setConstraint(2, true);

    // delete intersected faces, the last one first
    for (long k = intersectedFaces.size() - 1; k >= 0; --k) {
      deleteFace(intersectedFaces.get(k));
    }
    intersectedFaces.clear();
  }
}

template < class Tds >
void
_ConstrainedTriangulation2<Tds>::
remove(VertexHandle  v)
  // remove a vertex and updates the constrained edges of the new faces
  // precondition : there is no incident constraints, and the dimension is at most 1
{
  if  (numberOfVertices() == 1)     removeFirst(v);
  else if (numberOfVertices() == 2) removeSecond(v);
  else remove1D(v);
  return;
}

template < class Tds >
void
_ConstrainedTriangulation2<Tds>::
remove1D(VertexHandle  v)
{
  EdgeCirculator ec = incidentEdges(v), done(ec);
  do {
    (*ec).first->setConstraint(2,false);
  } while (++ec != done);
  Triangulation::remove1D(v);
}

template < class Tds >
void
_ConstrainedTriangulation2<Tds>::
removeConstrainedEdge(FaceHandle f, int i)
{
  f->setConstraint(i, false);
  if (dimension() == 2)
    (f->neighbor(i))->setConstraint(mirrorIndex(f,i), false);
  return;
}

template < class Tds >
inline  bool
_ConstrainedTriangulation2<Tds>::
areThereIncidentConstraints(VertexHandle v) const
{
  EdgeCirculator ec=incidentEdges(v), done(ec);
  if (ec == nullptr) return false;
  do {
    if(isConstrained(*ec)) return true;
    ec++;
  } while (ec != done);
  return false;
}

template < class Tds >
inline  bool
_ConstrainedTriangulation2<Tds>::
isConstrained(Edge e) const
{
  return (e.first)->isConstrained(e.second);
}

/**
 * Triangulates one of the cavities of a new constraint. It goes along the boundary, and each time
 * that three consecutive vertices turn to the inside, it joins the first one with the third one.
 * After that it goes back one vertex.
 *
 * It is not the algorithm CavityCDT of section [SHEW2015].3, that inserts the vertices of the
 * cavity in random order and gives its constrained Delaunay triangulation in expected linear time
 * (theorem 2 of section [SHEW2015].4). Here the time is always linear, but the result is any
 * triangulation of the cavity. `_ConstrainedDelaunayTriangulation2` then makes it Delaunay with
 * flips.
 */
template < class Tds >
void
_ConstrainedTriangulation2<Tds>::
triangulateHalfHole(ListEdges & listEdges,  ListEdges & newEdges)
  // triangulates the  polygon whose boundary consists of listEdges
  // plus the edge ab joining the two endpoints of listEdges
  // the orientation of the polygon (as provided by listEdges) must
  // be cw
  // the edges of listEdges are assumed to be edges of a
  // triangulation that will be updated by the procedure
  // the edges that are created are put in list newEdges
  // takes linear time
{
  VertexHandle va; // first vertex of listEdges
  FaceHandle newlf;
  FaceHandle n1,n2,n;
  int ind1, ind2,ind;
  _Orientation orient;

  // The edges that remain are the ones from the first one to current, and the
  // ones from next to the last one.
  long current = 0;
  long next = 1;

  va=(listEdges.get(0).first)->vertex(ccw(listEdges.get(0).second));

  do
    {
      n1=listEdges.get(current).first;
      ind1=listEdges.get(current).second;
      // in case n1 is no longer a triangle of the new triangulation
      if ( n1->neighbor(ind1) != FaceHandle() ) {
        n=n1->neighbor(ind1);
        //ind=mirrorIndex(n1,ind1);
        // mirrorIndex does not work in this case
        ind = cw(n->index(n1->vertex(cw(ind1))));
        n1=n->neighbor(ind);
        ind1= mirrorIndex(n,ind);
      }
      n2=listEdges.get(next).first;
      ind2=listEdges.get(next).second;
      // in case n2 is no longer a triangle of the new triangulation
      if (n2->neighbor(ind2) != FaceHandle() ) {
        n=n2->neighbor(ind2);
        // ind=mirrorIndex(n2,ind2);
        // mirrorIndex does not work in this case
        ind = cw(n->index(n2->vertex(cw(ind2))));
        n2=n->neighbor(ind);
        ind2= mirrorIndex(n,ind);
      }

      VertexHandle v0=n1->vertex(ccw(ind1));
      VertexHandle v1=n1->vertex(cw(ind1));
      VertexHandle v2=n2->vertex(cw(ind2));
      orient = orientation(v0->point(),v1->point(),v2->point());
      switch (orient) {
      case RIGHT_TURN :
        // creates the new triangle v0v1v2
        // updates the neighbors, the constraints
        //and the list of new edges
        newlf = createFace(v0,v2,v1);
        newEdges.add(Edge(newlf,2));
        newlf->setNeighbor(1, n1);
        newlf->setNeighbor(0, n2);
        n1->setNeighbor(ind1, newlf);
        n2->setNeighbor(ind2, newlf);
        if (n1->isConstrained(ind1)) {
          newlf->setConstraint(1,true);
        }
        if (n2->isConstrained(ind2)) {
          newlf->setConstraint(0,true);
        }
        // v0, v1 or v2.face() may have been removed
        v0->setFace(newlf);
        v1->setFace(newlf);
        v2->setFace(newlf);
        // update listEdges
        listEdges.set(current, Edge(newlf,2));
        ++next;
        if (v0 != va) {
          --next;
          listEdges.set(next, listEdges.get(current));
          --current;
        }
        break;
      case LEFT_TURN :
      case COLLINEAR :
        ++current;
        listEdges.set(current, listEdges.get(next));
        ++next;
        break;
      }
    } while (next != listEdges.size());
}

#endif //CGAL_CONSTRAINED_TRIANGULATION_2_H
