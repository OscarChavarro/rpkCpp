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
virtualInsert(const Point& a, FaceHandle startRef)
// virtual version of insert
{
  return insert(a,startRef);
}

_ConstrainedTriangulation2::VertexHandle
_ConstrainedTriangulation2::
virtualInsert(const Point& a,
              LocateType lt,
              FaceHandle locRef,
              int li )
// virtual version of insert
{
  return insert(a,lt,locRef,li);
}

_ConstrainedTriangulation2::VertexHandle
_ConstrainedTriangulation2::
insert(const Point& a, FaceHandle startRef)
// inserts point a
// in addition to what is done for non constrained triangulations
// constrained edges are updated
{
  /// ARENA: face of the `_CompactContainer` of the triangulation; valid until it is erased.
  FaceHandle locRef = NULL;
  int li;
  LocateType lt;
  locRef = locate(a, lt, li, startRef);
  return _ConstrainedTriangulation2::insert(a,lt,locRef,li);
}

_ConstrainedTriangulation2::VertexHandle
_ConstrainedTriangulation2::
insert(const Point& a, LocateType lt, FaceHandle locRef, int li)
// insert a point p, whose localization is known (lt, f, i)
// in addition to what is done for non constrained triangulations
// constrained edges are updated
{
  /// ARENA: vertex of the `_CompactContainer` of the triangulation; valid until it is erased.
  VertexHandle vaRef = NULL;
  /// ARENA: `v1Ref`, `v2Ref`: vertex of the `_CompactContainer` of the triangulation; valid until
  /// it is erased.
  VertexHandle v1Ref = NULL, v2Ref = NULL;
  BOOLEAN insertInConstrainedEdge = FALSE;

  ArrayList<VertexPair> constrainedEdges;
  BOOLEAN oneDimensional = FALSE;
  if(dimension() == 1){
    oneDimensional = TRUE;
    for(FiniteEdgesIterator it = finiteEdgesBegin();
        it != finiteEdgesEnd();
        ++it){
      if(isConstrained(*it)){
        constrainedEdges.add(VertexPair((*it).getFirst()->vertex(cw((*it).getSecond())),
                                         (*it).getFirst()->vertex(ccw((*it).getSecond()))));
      }
    }
  }
  if ( lt == _Triangulation2::EDGE && locRef->isConstrained(li) )
  {
    insertInConstrainedEdge = TRUE;
    v1Ref=locRef->vertex(ccw(li)); //endpoint of the constraint
    v2Ref=locRef->vertex(cw(li)); // endpoint of the constraint
  }

  vaRef = _Triangulation2::insert(a,lt,locRef,li);

  if(oneDimensional && (dimension() == 2)){
    for(long k = 0; k < constrainedEdges.size(); ++k){
      const VertexPair& vp = constrainedEdges.get(k);
      /// ARENA: face of the `_CompactContainer` of the triangulation; valid until it is erased.
      FaceHandle fhRef = NULL;
      int i;
      if(isEdge(vp.getFirst(), vp.getSecond(), fhRef,i)){
        fhRef->setConstraint(i,TRUE);
        const Edge mirrored = mirrorEdge(Edge(fhRef,i));
        mirrored.getFirst()->setConstraint(mirrored.getSecond(),TRUE);
      }
    }
  }

  if (insertInConstrainedEdge)
    updateConstraintsIncident(vaRef, v1Ref,v2Ref);
  else if(lt != _Triangulation2::VERTEX)
    clearConstraintsIncident(vaRef);

  if (dimension() == 2)
    updateConstraintsOpposite(vaRef);

  return vaRef;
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
insertConstraint(VertexHandle  vaaRef, VertexHandle vbbRef)
// forces the constraint [va,vb]
// [va,vb] will eventually be split into several edges
// if a vertex vc of t lies on segment ab
// or if ab intersect some constrained edges
{
  if(vaaRef == vbbRef){
    return;
  }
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
    if(includesEdge(vaaRef,vbbRef,viRef,frRef,i))
    {
      markConstraint(frRef,i);
      if (viRef != vbbRef)  {
        stack.push(VertexPair(viRef,vbbRef));
      }
      continue;
    }

    ListFaces intersectedFaces;
    ListEdges conflictBoundaryAb, conflictBoundaryBa;
    BOOLEAN intersection  = findIntersectedFaces( vaaRef, vbbRef,
                                                 intersectedFaces,
                                                 conflictBoundaryAb,
                                                 conflictBoundaryBa,
                                                 viRef);
    if ( intersection) {
      if (viRef != vaaRef && viRef != vbbRef) {
        stack.push(VertexPair(vaaRef,viRef));
        stack.push(VertexPair(viRef,vbbRef));
      }
      else{
        stack.push(VertexPair(vaaRef,vbbRef));
      }
      continue;
    }

    //no intersection
    triangulateHole(intersectedFaces,
                    conflictBoundaryAb,
                    conflictBoundaryBa);

    if (viRef != vbbRef) {
      stack.push(VertexPair(viRef,vbbRef));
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
 * [SHEW2015].8), here it is always done around `vaaRef`, in the constructor of
 * `_TriangulationLineFaceCirculator2`. The walk also stops at the first constraint that it finds.
 */
BOOLEAN
_ConstrainedTriangulation2::
findIntersectedFaces(VertexHandle vaaRef,
                     VertexHandle vbbRef,
                     ListFaces & intersectedFaces,
                     ListEdges & listAb,
                     ListEdges & listBa,
                     VertexHandle & viRef)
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
  const Point& aa = vaaRef->point();
  const Point& bb = vbbRef->point();
  LineFaceCirculator currentFace(vaaRef, this, bb);
  int ind=currentFace->index(vaaRef);

  // to deal with the case where the first crossed edge
  // is constrained

  if(currentFace->isConstrained(ind)) {
    viRef=intersect(currentFace, ind, vaaRef, vbbRef);
    return TRUE;
  }

  /// ARENA: face of the `_CompactContainer` of the triangulation; valid until it is erased.
  FaceHandle lfRef= currentFace->neighbor(ccw(ind));
  /// ARENA: face of the `_CompactContainer` of the triangulation; valid until it is erased.
  FaceHandle rfRef= currentFace->neighbor(cw(ind));
  _Orientation orient;
  /// ARENA: face of the `_CompactContainer` of the triangulation; valid until it is erased.
  FaceHandle previousFaceRef = NULL;
  /// ARENA: vertex of the `_CompactContainer` of the triangulation; valid until it is erased.
  VertexHandle currentVertexRef = NULL;

  listAb.add(Edge(lfRef, lfRef->index(currentFace)));
  listBa.add(Edge(rfRef, rfRef->index(currentFace)));
  intersectedFaces.add(currentFace);

  // initcd
  previousFaceRef=currentFace;
  ++currentFace;
  ind=currentFace->index(previousFaceRef);
  currentVertexRef=currentFace->vertex(ind);

  // loop over triangles intersected by ab
  BOOLEAN done = FALSE;
  while (currentVertexRef != vbbRef && !done)  {
    orient = orientation(aa,bb,currentVertexRef->point());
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
        viRef = intersect(currentFace, i1, vaaRef,vbbRef);
        return TRUE;
      }
      else {
        lfRef= currentFace->neighbor(i2);
        intersectedFaces.add(currentFace);
        if (orient == LEFT_TURN)
          listAb.add(Edge(lfRef, lfRef->index(currentFace)));
        else // orient == RIGHT_TURN
          listBa.add(Edge(lfRef, lfRef->index(currentFace)));
        previousFaceRef=currentFace;
        ++currentFace;
        ind=currentFace->index(previousFaceRef);
        currentVertexRef=currentFace->vertex(ind);
      }
      break;
    }
  }

  // last triangle
  viRef = currentVertexRef;
  intersectedFaces.add(currentFace);
  lfRef= currentFace->neighbor(cw(ind));
  listAb.add(Edge(lfRef, lfRef->index(currentFace)));
  rfRef= currentFace->neighbor(ccw(ind));
  listBa.add(Edge(rfRef, rfRef->index(currentFace)));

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
insertIntersection(FaceHandle fRef, int i,
                   VertexHandle vaaRef,
                   VertexHandle vbbRef,
                   VertexHandle vccRef,
                   VertexHandle vddRef,
                   const Point& pa,
                   const Point& pb,
                   const Point& pc,
                   const Point& pd)
{
  Point pi;
  BOOLEAN ok = intersection(pa, pb, pc, pd, pi);

  /// ARENA: vertex of the `_CompactContainer` of the triangulation; valid until it is erased.
  VertexHandle viRef = NULL;
  if ( !ok ) {  //intersection detected but not computed
    int intIndex = limitIntersection(pa, pb, pc, pd);
    switch(intIndex){
    case 0 : viRef = vaaRef; break;
    case 1 : viRef = vbbRef; break;
    case 2 : viRef = vccRef; break;
    case 3 : viRef = vddRef; break;
    }
    if(viRef == vaaRef || viRef == vbbRef) {
      removeConstrainedEdge(fRef, i);
    }
  }
  else{ //intersection computed
    if(intersectionNotInTheTwoTriangles(fRef, i, pc, pd, pi))
    {
      // now compute the exact intersection point
      pi = _PlanarConstructions::closestToCrossing(_PlanarSegment(pa, pb),
                                                  _PlanarSegment(pc, pd));
      if (intersectionNotInTheTwoTriangles(fRef, i, pc, pd, pi)) {
        // If the most-exact intersection point is not in the union of the two
        // triangles, then snap to `pc` or `pd`...
        if(_PlanarPredicates::compareDistance(pi, pc, pd) < 0) {
          viRef = vccRef;
        } else {
          viRef = vddRef;
        }
      }
    }
    if(viRef != vccRef && viRef != vddRef) {
      removeConstrainedEdge(fRef, i);
      viRef = virtualInsert(pi, fRef);
    }
  }
  return viRef;
}

/**
 * Whether the point is outside of the two triangles of the edge (f,i), whose ends are `pc` and `pd`.
 *
 * C++ port note: in cpp it is a lambda of `insertIntersection`.
 */
BOOLEAN
_ConstrainedTriangulation2::
intersectionNotInTheTwoTriangles(FaceHandle fRef, int i,
                                 const Point& pc,
                                 const Point& pd,
                                 const Point& pi) const
{
  if(orientation(pc,pd,pi) == RIGHT_TURN) {
    // check if `pi` is in the triangle (pc, pd, p0)
    const Point& p0 = fRef->vertex(i)->point();
    if(orientation(p0, pc, pi) == LEFT_TURN || orientation(pd, p0, pi) == LEFT_TURN) {
      return TRUE;
    }
  } else {
    // orientation(pd, pc, pi) != LEFT_TURN
    const Edge edge = mirrorEdge(Edge(fRef, i));
    // check if `pi` is in the triangle (pd, pc, p1)
    const Point& p1 = edge.getFirst()->vertex(edge.getSecond())->point();
    if(orientation(pc, p1, pi) == LEFT_TURN || orientation(p1, pd, pi) == LEFT_TURN) {
      return TRUE;
    }
  }
  return FALSE;
}

/** Replaces a constraint by its two parts, at each side of the segment that crosses it. */
_ConstrainedTriangulation2::VertexHandle
_ConstrainedTriangulation2::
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
  VertexHandle viRef = insertIntersection(fRef, i, vaaRef, vbbRef, vccRef, vddRef, pa, pb, pc, pd);

  // vi == vc or vi == vd may happen even if intersection==true
  // due to approximate construction of the intersection
  if (viRef != vccRef && viRef != vddRef) {
    insertConstraint(vccRef,viRef);
    insertConstraint(viRef, vddRef);
  }
  else {
    insertConstraint(vccRef,vddRef);
  }
  return viRef;
}

void
_ConstrainedTriangulation2::
updateConstraintsIncident(VertexHandle vaRef,
                          VertexHandle c1Ref,
                          VertexHandle c2Ref)
  // update status of edges incident to a
  // after insertion in the  constrained edge c1c2
{
  if (dimension() == 0) return;
  if (dimension()== 1) {
    EdgeCirculator ec=incidentEdges(vaRef), done(ec);
    do {
      ((*ec).getFirst())->setConstraint(2,TRUE);
    }while (++ec != done);
  }
  else{
    //dimension() ==2
    int cwi, ccwi, indf;
    FaceCirculator fc=incidentFaces(vaRef), done(fc);
    do {
      indf = fc->index(vaRef);
      cwi=cw(indf);
      ccwi=ccw(indf);
      if ((fc->vertex(cwi) == c1Ref)||(fc->vertex(cwi) == c2Ref)) {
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
clearConstraintsIncident(VertexHandle vaRef)
// make the edges incident to a newly created vertex unconstrained
{
 EdgeCirculator ec=incidentEdges(vaRef), done(ec);
 /// ARENA: face of the `_CompactContainer` of the triangulation; valid until it is erased.
 FaceHandle fRef = NULL;
 int indf;
  if ( !ec.isEmpty()){
    do {
      fRef = (*ec).getFirst() ;
      indf = (*ec).getSecond();
      fRef->setConstraint(indf,FALSE);
      if (dimension() == 2) {
        fRef->neighbor(indf)->setConstraint(mirrorIndex(fRef,indf),FALSE);
      }
    } while (++ec != done);
  }
  return;
}

void
_ConstrainedTriangulation2::
updateConstraintsOpposite(VertexHandle vaRef)
  // update status of edges opposite to a
  // after insertion of a
{
  /// ARENA: `fRef`, `startRef`: face of the `_CompactContainer` of the triangulation; valid until
  /// it is erased.
  FaceHandle fRef=vaRef->face(), startRef=fRef;
  int indf;
  do {
    indf = fRef->index(vaRef);
    if (fRef->neighbor(indf)->isConstrained(mirrorIndex(fRef,indf)) ) {
      fRef->setConstraint(indf,TRUE);
    }
    else {
      fRef->setConstraint(indf,FALSE);
    }
    fRef= fRef->neighbor(ccw(indf)); // turns ccw around va
  } while (fRef != startRef);
  return;
}

void
_ConstrainedTriangulation2::
updateConstraints( const ListEdges &hole)
{
  for (long k = 0; k < hole.size(); ++k) {
    /// ARENA: face of the `_CompactContainer` of the triangulation; valid until it is erased.
    const FaceHandle fRef = hole.get(k).getFirst();
    const int i = hole.get(k).getSecond();
    if ( fRef->isConstrained(i) )
      (fRef->neighbor(i))->setConstraint(mirrorIndex(fRef,i),TRUE);
    else (fRef->neighbor(i))->setConstraint(mirrorIndex(fRef,i),FALSE);
  }
}

void
_ConstrainedTriangulation2::
markConstraint(FaceHandle frRef, int i)
{
  if (dimension()==1) frRef->setConstraint(2, TRUE);
  else{
    frRef->setConstraint(i,TRUE);
    frRef->neighbor(i)->setConstraint(mirrorIndex(frRef,i),TRUE);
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
    /// ARENA: `frRef`, `flRef`: face of the `_CompactContainer` of the triangulation; valid until
    /// it is erased.
    FaceHandle frRef = NULL, flRef = NULL;
    flRef=conflictBoundaryAb.get(0).getFirst();
    frRef=conflictBoundaryBa.get(0).getFirst();
    flRef->setNeighbor(2, frRef);
    frRef->setNeighbor(2, flRef);
    flRef->setConstraint(2, TRUE);
    frRef->setConstraint(2, TRUE);

    // delete intersected faces, the last one first
    for (long k = intersectedFaces.size() - 1; k >= 0; --k) {
      deleteFace(intersectedFaces.get(k));
    }
    intersectedFaces.clear();
  }
}

void
_ConstrainedTriangulation2::
remove(VertexHandle  vRef)
  // remove a vertex and updates the constrained edges of the new faces
  // precondition : there is no incident constraints, and the dimension is at most 1
{
  if  (numberOfVertices() == 1)     removeFirst(vRef);
  else if (numberOfVertices() == 2) removeSecond(vRef);
  else remove1D(vRef);
  return;
}

void
_ConstrainedTriangulation2::
remove1D(VertexHandle  vRef)
{
  EdgeCirculator ec = incidentEdges(vRef), done(ec);
  do {
    (*ec).getFirst()->setConstraint(2,FALSE);
  } while (++ec != done);
  _Triangulation2::remove1D(vRef);
}

void
_ConstrainedTriangulation2::
removeConstrainedEdge(FaceHandle fRef, int i)
{
  fRef->setConstraint(i, FALSE);
  if (dimension() == 2)
    (fRef->neighbor(i))->setConstraint(mirrorIndex(fRef,i), FALSE);
  return;
}

BOOLEAN
_ConstrainedTriangulation2::
areThereIncidentConstraints(VertexHandle vRef) const
{
  EdgeCirculator ec=incidentEdges(vRef), done(ec);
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
  return (e.getFirst())->isConstrained(e.getSecond());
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
  /// ARENA: vertex of the `_CompactContainer` of the triangulation; valid until it is erased.
  VertexHandle vaRef = NULL; // first vertex of listEdges
  /// ARENA: face of the `_CompactContainer` of the triangulation; valid until it is erased.
  FaceHandle newlfRef = NULL;
  /// ARENA: `n1Ref`, `n2Ref`, `nRef`: face of the `_CompactContainer` of the triangulation; valid
  /// until it is erased.
  FaceHandle n1Ref = NULL, n2Ref = NULL, nRef = NULL;
  int ind1, ind2,ind;
  _Orientation orient;

  // The edges that remain are the ones from the first one to current, and the
  // ones from next to the last one.
  long current = 0;
  long next = 1;

  vaRef=(listEdges.get(0).getFirst())->vertex(ccw(listEdges.get(0).getSecond()));

  do
    {
      n1Ref=listEdges.get(current).getFirst();
      ind1=listEdges.get(current).getSecond();
      // in case n1 is no longer a triangle of the new triangulation
      if ( n1Ref->neighbor(ind1) != NULL ) {
        nRef=n1Ref->neighbor(ind1);
        //ind=mirrorIndex(n1,ind1);
        // mirrorIndex does not work in this case
        ind = cw(nRef->index(n1Ref->vertex(cw(ind1))));
        n1Ref=nRef->neighbor(ind);
        ind1= mirrorIndex(nRef,ind);
      }
      n2Ref=listEdges.get(next).getFirst();
      ind2=listEdges.get(next).getSecond();
      // in case n2 is no longer a triangle of the new triangulation
      if (n2Ref->neighbor(ind2) != NULL ) {
        nRef=n2Ref->neighbor(ind2);
        // ind=mirrorIndex(n2,ind2);
        // mirrorIndex does not work in this case
        ind = cw(nRef->index(n2Ref->vertex(cw(ind2))));
        n2Ref=nRef->neighbor(ind);
        ind2= mirrorIndex(nRef,ind);
      }

      /// ARENA: vertex of the `_CompactContainer` of the triangulation; valid until it is erased.
      VertexHandle v0Ref=n1Ref->vertex(ccw(ind1));
      /// ARENA: vertex of the `_CompactContainer` of the triangulation; valid until it is erased.
      VertexHandle v1Ref=n1Ref->vertex(cw(ind1));
      /// ARENA: vertex of the `_CompactContainer` of the triangulation; valid until it is erased.
      VertexHandle v2Ref=n2Ref->vertex(cw(ind2));
      orient = orientation(v0Ref->point(),v1Ref->point(),v2Ref->point());
      switch (orient) {
      case RIGHT_TURN :
        // creates the new triangle v0v1v2
        // updates the neighbors, the constraints
        //and the list of new edges
        newlfRef = createFace(v0Ref,v2Ref,v1Ref);
        newEdges.add(Edge(newlfRef,2));
        newlfRef->setNeighbor(1, n1Ref);
        newlfRef->setNeighbor(0, n2Ref);
        n1Ref->setNeighbor(ind1, newlfRef);
        n2Ref->setNeighbor(ind2, newlfRef);
        if (n1Ref->isConstrained(ind1)) {
          newlfRef->setConstraint(1,TRUE);
        }
        if (n2Ref->isConstrained(ind2)) {
          newlfRef->setConstraint(0,TRUE);
        }
        // v0, v1 or v2.face() may have been removed
        v0Ref->setFace(newlfRef);
        v1Ref->setFace(newlfRef);
        v2Ref->setFace(newlfRef);
        // update listEdges
        listEdges.set(current, Edge(newlfRef,2));
        ++next;
        if (v0Ref != vaRef) {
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
  /// ARENA: vertex of the `_CompactContainer` of the triangulation; valid until it is erased.
  VertexHandle vRef = _Triangulation2::starHole(p, boundary, reusable);
  // restore constraint status for new faces.
  int vindex;
  /// ARENA: face of the `_CompactContainer` of the triangulation; valid until it is erased.
  FaceHandle fhRef = NULL;
  int ih;
  FaceCirculator fc = incidentFaces(vRef), done(fc);
  do {
    vindex = fc->index(vRef);
    fc->setConstraint(cw(vindex), FALSE);
    fc->setConstraint(ccw(vindex), FALSE);
    fhRef = fc->neighbor(vindex);
    ih = mirrorIndex(fc,vindex);
    fc->setConstraint(vindex, fhRef->isConstrained(ih));
  } while (++fc != done);
  return vRef;
}
