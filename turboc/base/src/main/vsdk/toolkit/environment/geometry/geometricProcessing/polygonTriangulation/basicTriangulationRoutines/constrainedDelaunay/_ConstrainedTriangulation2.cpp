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

#include "java/util/ArrayDeque.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/constrainedDelaunay/_ConstrainedTriangulation2.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/planar/_PlanarBox.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/planar/_PlanarConstructions.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/planar/_PlanarLine.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/planar/_PlanarPredicates.h"

/**
 * Point where the segments cross each other. It is an end of the segments when it is as close to it
 * as the rounding errors. It is not in the articles, that do not allow segments that cross.
 */
static BOOLEAN
intersection(const Vector2Dd& pa,
             const Vector2Dd& pb,
             const Vector2Dd& pc,
             const Vector2Dd& pd,
             Vector2Dd& pi)
{
  if(!_PlanarConstructions::intersect(_PlanarSegment(pa, pb), _PlanarSegment(pc, pd), pi)) {
    return FALSE;
  }
  if(pi == pa || pi == pb || pi == pc || pi == pd) {
    return TRUE;
  }

  _PlanarBox box(pi);
  box.dilate(4);
  if(box.contains(pa)) pi = pa;
  if(box.contains(pb)) pi = pb;
  if(box.contains(pc)) pi = pc;
  if(box.contains(pd)) pi = pd;
  return TRUE;
}

/** Index of the end that is the closest one to the other segment. */
static int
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

_ConstrainedTriangulation2::VertexHandle
_ConstrainedTriangulation2::
virtualInsert(const Point& a, FaceHandle start)
// virtual version of insert
{
  return insert(a,start);
}

_ConstrainedTriangulation2::VertexHandle
_ConstrainedTriangulation2::
virtualInsert(const Point& a,
              LocateType lt,
              FaceHandle loc,
              int li )
// virtual version of insert
{
  return insert(a,lt,loc,li);
}

_ConstrainedTriangulation2::VertexHandle
_ConstrainedTriangulation2::
insert(const Point& a, FaceHandle start)
// inserts point a
// in addition to what is done for non constrained triangulations
// constrained edges are updated
{
  FaceHandle loc = NULL;
  int li;
  LocateType lt;
  loc = locate(a, lt, li, start);
  return _ConstrainedTriangulation2::insert(a,lt,loc,li);
}

_ConstrainedTriangulation2::VertexHandle
_ConstrainedTriangulation2::
insert(const Point& a, LocateType lt, FaceHandle loc, int li)
// insert a point p, whose localization is known (lt, f, i)
// in addition to what is done for non constrained triangulations
// constrained edges are updated
{
  VertexHandle va = NULL;
  VertexHandle v1 = NULL, v2 = NULL;
  BOOLEAN insertInConstrainedEdge = FALSE;

  ArrayList<VertexPair> constrainedEdges;
  BOOLEAN oneDimensional = FALSE;
  if(dimension() == 1){
    oneDimensional = TRUE;
    for(FiniteEdgesIterator it = finiteEdgesBegin();
        it != finiteEdgesEnd();
        ++it){
      if(isConstrained(*it)){
        constrainedEdges.add(VertexPair((*it).first->vertex(cw((*it).second)),
                                         (*it).first->vertex(ccw((*it).second))));
      }
    }
  }
  if ( lt == _Triangulation2::EDGE && loc->isConstrained(li) )
  {
    insertInConstrainedEdge = TRUE;
    v1=loc->vertex(ccw(li)); //endpoint of the constraint
    v2=loc->vertex(cw(li)); // endpoint of the constraint
  }

  va = _Triangulation2::insert(a,lt,loc,li);

  if(oneDimensional && (dimension() == 2)){
    for(long k = 0; k < constrainedEdges.size(); ++k){
      const VertexPair& vp = constrainedEdges.get(k);
      FaceHandle fh = NULL;
      int i;
      if(isEdge(vp.first, vp.second, fh,i)){
        fh->setConstraint(i,TRUE);
        const Edge mirrored = mirrorEdge(Edge(fh,i));
        mirrored.first->setConstraint(mirrored.second,TRUE);
      }
    }
  }

  if (insertInConstrainedEdge)
    updateConstraintsIncident(va, v1,v2);
  else if(lt != _Triangulation2::VERTEX)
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
void
_ConstrainedTriangulation2::
insertConstraint(VertexHandle  vaa, VertexHandle vbb)
// forces the constraint [va,vb]
// [va,vb] will eventually be split into several edges
// if a vertex vc of t lies on segment ab
// or if ab intersect some constrained edges
{
  if(vaa == vbb){
    return;
  }
  ArrayDeque<VertexPair> stack;
  stack.push(VertexPair(vaa,vbb));

  while(! stack.isEmpty()){
    const VertexPair constraint = stack.pop();
    vaa = constraint.first;
    vbb = constraint.second;
    VertexHandle vi = NULL;

    FaceHandle fr = NULL;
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
    BOOLEAN intersection  = findIntersectedFaces( vaa, vbb,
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
BOOLEAN
_ConstrainedTriangulation2::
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
  LineFaceCirculator currentFace(vaa, this, bb);
  int ind=currentFace->index(vaa);

  // to deal with the case where the first crossed edge
  // is constrained

  if(currentFace->isConstrained(ind)) {
    vi=intersect(currentFace, ind, vaa, vbb);
    return TRUE;
  }

  FaceHandle lf= currentFace->neighbor(ccw(ind));
  FaceHandle rf= currentFace->neighbor(cw(ind));
  _Orientation orient;
  FaceHandle previousFace = NULL;
  VertexHandle currentVertex = NULL;

  listAb.add(Edge(lf, lf->index(currentFace)));
  listBa.add(Edge(rf, rf->index(currentFace)));
  intersectedFaces.add(currentFace);

  // initcd
  previousFace=currentFace;
  ++currentFace;
  ind=currentFace->index(previousFace);
  currentVertex=currentFace->vertex(ind);

  // loop over triangles intersected by ab
  BOOLEAN done = FALSE;
  while (currentVertex != vbb && !done)  {
    orient = orientation(aa,bb,currentVertex->point());
    int i1, i2;
    switch (orient) {
    case COLLINEAR :
      done = TRUE; // currentVertex is the new endpoint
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
        return TRUE;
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
  return FALSE;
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
_ConstrainedTriangulation2::VertexHandle
_ConstrainedTriangulation2::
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
  BOOLEAN ok = intersection(pa, pb, pc, pd, pi);

  VertexHandle vi = NULL;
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
    if(intersectionNotInTheTwoTriangles(f, i, pc, pd, pi))
    {
      // now compute the exact intersection point
      pi = _PlanarConstructions::closestToCrossing(_PlanarSegment(pa, pb),
                                                  _PlanarSegment(pc, pd));
      if (intersectionNotInTheTwoTriangles(f, i, pc, pd, pi)) {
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

/**
 * Whether the point is outside of the two triangles of the edge (f,i), whose ends are `pc` and `pd`.
 *
 * C++ port note: in cpp it is a lambda of `insertIntersection`.
 */
BOOLEAN
_ConstrainedTriangulation2::
intersectionNotInTheTwoTriangles(FaceHandle f, int i,
                                 const Point& pc,
                                 const Point& pd,
                                 const Point& pi) const
{
  if(orientation(pc,pd,pi) == RIGHT_TURN) {
    // check if `pi` is in the triangle (pc, pd, p0)
    const Point& p0 = f->vertex(i)->point();
    if(orientation(p0, pc, pi) == LEFT_TURN || orientation(pd, p0, pi) == LEFT_TURN) {
      return TRUE;
    }
  } else {
    // orientation(pd, pc, pi) != LEFT_TURN
    const Edge edge = mirrorEdge(Edge(f, i));
    // check if `pi` is in the triangle (pd, pc, p1)
    const Point& p1 = edge.first->vertex(edge.second)->point();
    if(orientation(pc, p1, pi) == LEFT_TURN || orientation(p1, pd, pi) == LEFT_TURN) {
      return TRUE;
    }
  }
  return FALSE;
}

/** Replaces a constraint by its two parts, at each side of the segment that crosses it. */
_ConstrainedTriangulation2::VertexHandle
_ConstrainedTriangulation2::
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

void
_ConstrainedTriangulation2::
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
      ((*ec).first)->setConstraint(2,TRUE);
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
          fc->setConstraint(ccwi,TRUE);
          fc->setConstraint(cwi,FALSE);
        }
        else {
          fc->setConstraint(ccwi,FALSE);
          fc->setConstraint(cwi,TRUE);
        }
        ++fc;
      } while (fc != done);
  }
}

void
_ConstrainedTriangulation2::
clearConstraintsIncident(VertexHandle va)
// make the edges incident to a newly created vertex unconstrained
{
 EdgeCirculator ec=incidentEdges(va), done(ec);
 FaceHandle f = NULL;
 int indf;
  if ( !ec.isEmpty()){
    do {
      f = (*ec).first ;
      indf = (*ec).second;
      f->setConstraint(indf,FALSE);
      if (dimension() == 2) {
        f->neighbor(indf)->setConstraint(mirrorIndex(f,indf),FALSE);
      }
    } while (++ec != done);
  }
  return;
}

void
_ConstrainedTriangulation2::
updateConstraintsOpposite(VertexHandle va)
  // update status of edges opposite to a
  // after insertion of a
{
  FaceHandle f=va->face(), start=f;
  int indf;
  do {
    indf = f->index(va);
    if (f->neighbor(indf)->isConstrained(mirrorIndex(f,indf)) ) {
      f->setConstraint(indf,TRUE);
    }
    else {
      f->setConstraint(indf,FALSE);
    }
    f= f->neighbor(ccw(indf)); // turns ccw around va
  } while (f != start);
  return;
}

void
_ConstrainedTriangulation2::
updateConstraints( const ListEdges &hole)
{
  for (long k = 0; k < hole.size(); ++k) {
    const FaceHandle f = hole.get(k).first;
    const int i = hole.get(k).second;
    if ( f->isConstrained(i) )
      (f->neighbor(i))->setConstraint(mirrorIndex(f,i),TRUE);
    else (f->neighbor(i))->setConstraint(mirrorIndex(f,i),FALSE);
  }
}

void
_ConstrainedTriangulation2::
markConstraint(FaceHandle fr, int i)
{
  if (dimension()==1) fr->setConstraint(2, TRUE);
  else{
    fr->setConstraint(i,TRUE);
    fr->neighbor(i)->setConstraint(mirrorIndex(fr,i),TRUE);
  }
  return;
}

void
_ConstrainedTriangulation2::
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
void
_ConstrainedTriangulation2::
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
    FaceHandle fr = NULL, fl = NULL;
    fl=conflictBoundaryAb.get(0).first;
    fr=conflictBoundaryBa.get(0).first;
    fl->setNeighbor(2, fr);
    fr->setNeighbor(2, fl);
    fl->setConstraint(2, TRUE);
    fr->setConstraint(2, TRUE);

    // delete intersected faces, the last one first
    for (long k = intersectedFaces.size() - 1; k >= 0; --k) {
      deleteFace(intersectedFaces.get(k));
    }
    intersectedFaces.clear();
  }
}

void
_ConstrainedTriangulation2::
remove(VertexHandle  v)
  // remove a vertex and updates the constrained edges of the new faces
  // precondition : there is no incident constraints, and the dimension is at most 1
{
  if  (numberOfVertices() == 1)     removeFirst(v);
  else if (numberOfVertices() == 2) removeSecond(v);
  else remove1D(v);
  return;
}

void
_ConstrainedTriangulation2::
remove1D(VertexHandle  v)
{
  EdgeCirculator ec = incidentEdges(v), done(ec);
  do {
    (*ec).first->setConstraint(2,FALSE);
  } while (++ec != done);
  _Triangulation2::remove1D(v);
}

void
_ConstrainedTriangulation2::
removeConstrainedEdge(FaceHandle f, int i)
{
  f->setConstraint(i, FALSE);
  if (dimension() == 2)
    (f->neighbor(i))->setConstraint(mirrorIndex(f,i), FALSE);
  return;
}

BOOLEAN
_ConstrainedTriangulation2::
areThereIncidentConstraints(VertexHandle v) const
{
  EdgeCirculator ec=incidentEdges(v), done(ec);
  if (ec.isEmpty()) return FALSE;
  do {
    if(isConstrained(*ec)) return TRUE;
    ec++;
  } while (ec != done);
  return FALSE;
}

BOOLEAN
_ConstrainedTriangulation2::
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
void
_ConstrainedTriangulation2::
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
  VertexHandle va = NULL; // first vertex of listEdges
  FaceHandle newlf = NULL;
  FaceHandle n1 = NULL, n2 = NULL, n = NULL;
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
      if ( n1->neighbor(ind1) != NULL ) {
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
      if (n2->neighbor(ind2) != NULL ) {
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
          newlf->setConstraint(1,TRUE);
        }
        if (n2->isConstrained(ind2)) {
          newlf->setConstraint(0,TRUE);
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

_ConstrainedTriangulation2::VertexHandle
_ConstrainedTriangulation2::
starHole(const Point& p,
         const ListEdges& boundary,
         const ListFaces& reusable)
{
  VertexHandle v = _Triangulation2::starHole(p, boundary, reusable);
  // restore constraint status for new faces.
  int vindex;
  FaceHandle fh = NULL;
  int ih;
  FaceCirculator fc = incidentFaces(v), done(fc);
  do {
    vindex = fc->index(v);
    fc->setConstraint(cw(vindex), FALSE);
    fc->setConstraint(ccw(vindex), FALSE);
    fh = fc->neighbor(vindex);
    ih = mirrorIndex(fc,vindex);
    fc->setConstraint(vindex, fh->isConstrained(ih));
  } while (++fc != done);
  return v;
}
