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
// Author(s)     : Mariette Yvinec

// References:
// [SHEW2015] Shewchuk, J. R. and Brown, B. C. "Fast Segment Insertion and
//     Incremental Construction of Constrained Delaunay Triangulations".
//     Computational Geometry 48(8), 2015, pp. 554-574.
// [DEVI2002] Devillers, O., Pion, S. and Teillaud, M. "Walking in a
//     Triangulation". International Journal of Foundations of Computer Science
//     13(2), 2002, pp. 181-199.

#ifndef CGAL_TRIANGULATION_LINE_FACE_CIRCULATOR_2_H
#define CGAL_TRIANGULATION_LINE_FACE_CIRCULATOR_2_H

#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/constrainedDelaunay/_Sign.h"

/**
 * Walk through the faces that are crossed by the ray from a vertex to a point. It is the one that
 * section [SHEW2015].3 uses to find the triangles that a new constraint crosses. It is the straight
 * walk of section [DEVI2002].3.1.
 *
 * `State` says how the line enters in the face and how it leaves it, through a vertex or through
 * an edge. That way it also handles the degenerate cases, where the line goes through a vertex or
 * along an edge (section [DEVI2002].3.3).
 */
template <class Triangulation_ > //  < class Gt, class Tds >
class _TriangulationLineFaceCirculator2
  :   public _TriangulationCwCcw2
{
public:

  typedef _TriangulationLineFaceCirculator2<Triangulation_> LineFaceCirculator;
  typedef Triangulation_                      Triangulation;
  typedef typename Triangulation_::TriangulationDataStructure Tds;
  typedef typename Tds::Face                   Face;
  typedef typename Tds::VertexHandle          VertexHandle;
  typedef typename Tds::FaceHandle            FaceHandle;
  typedef typename Tds::FaceCirculator        FaceCirculator;

  typedef typename Triangulation::Point       Point;

   enum State {UNDEFINED = -1,
               VERTEX_VERTEX,
               VERTEX_EDGE,
               EDGE_VERTEX,
               EDGE_EDGE};

private:
  FaceHandle pos;
  const Triangulation* triangulation;
  State state;
  int vertexIndex;
  Point origin, target;

public:

  _TriangulationLineFaceCirculator2(VertexHandle v,
                                    const Triangulation* tr,
                                    const Point& dir);

  LineFaceCirculator&   operator++() ;
  Face*                   operator->() {return &*pos;}
  operator FaceHandle() const {return pos;}

private:
  void increment();
};

/**
 * Finds the first face with a turn around the vertex: it is the "rotary traversal" of section
 * [SHEW2015].3, and the initialization step of section [DEVI2002].3.1.
 */
template < class Triangulation >
_TriangulationLineFaceCirculator2<Triangulation>::
_TriangulationLineFaceCirculator2(VertexHandle v,
                                  const Triangulation* tr,
                                  const Point& dir)
  :pos(), triangulation(tr), state(UNDEFINED)
  // begin at the face incident to v, traversed by the ray from v to
  // dir
  // or null iterator
{
  origin=v->point();
  target=dir;

  // find a finite vertex to the left of the line
  // if there is no, the line_face_circulator is null
  FaceCirculator fc = triangulation->incidentFaces(v);
  FaceCirculator done(fc);
  int ic = fc->index(v);
  VertexHandle  vt= fc->vertex(cw(ic));
   while( triangulation->isInfinite(vt) ||
          triangulation->orientation(origin, target, vt->point()) != LEFT_TURN) {
    ++fc;
    ic = fc->index(v);
    vt= fc->vertex(cw(ic));
    if (fc == done) { triangulation=nullptr; return;}
  }

  // now vt is finite and to the left of the line
  VertexHandle vr = fc-> vertex(ccw(ic));
  _Orientation pqr = RIGHT_TURN; // warning "pqr might be used uninitialized"
  while ( (!triangulation->isInfinite(vr)) &&
          (pqr = triangulation->orientation(origin, target, vr->point()))== LEFT_TURN ) {
    --fc;
    ic = fc->index(v);
    vr = fc-> vertex(ccw(ic));
  }

  // vr can be infinite or finite.
  // If finite [pqr] is COLLINEAR or RIGHT_TURN
  // reset vt and conclude.  vt is still finite and [pqt] still LEFT_TURN
  ic = fc->index(v);
  vt= fc->vertex(cw(ic));
  if (triangulation->isInfinite(vr)) {
    --fc;
    ic = fc->index(v);
    vr = fc->vertex(ccw(ic));
    pqr = triangulation->orientation(origin, target, vr->point());
    switch(pqr){
    case RIGHT_TURN:
    case COLLINEAR:
      ++fc;
      ic = fc->index(triangulation->infiniteVertex());
      pos = fc;
      state = VERTEX_VERTEX;
      vertexIndex = ic;
      break;
    case LEFT_TURN:
     triangulation = nullptr;
     break;
    }
  }
  else if (pqr == COLLINEAR) {
    pos = fc;
    state = VERTEX_VERTEX;
    vertexIndex = ccw(ic);
   }
  else { // pqr==RIGHT_TURN
    pos = fc;
    state = VERTEX_EDGE;
    vertexIndex = ic ;
  }
  return;
}

/**
 * Goes to the next face. When the line enters through an edge, the orientation of the opposite
 * vertex decides through which of the other two edges, or through that vertex, it leaves. When the
 * line goes through a vertex, there is a turn around it to find the next face.
 */
template < class Triangulation >
inline
void
_TriangulationLineFaceCirculator2<Triangulation>::
increment()
{
  if(state == VERTEX_VERTEX || state == EDGE_VERTEX) {
    _Orientation o;
    do{
      FaceHandle n = pos->neighbor(cw(vertexIndex));
      vertexIndex = n->index(pos);
      pos = n;
      if (pos->vertex(vertexIndex) == triangulation->infiniteVertex()){
        o = COLLINEAR;
        vertexIndex = cw(vertexIndex);
        break;
      }
      o = triangulation->orientation(origin, target, pos->vertex(vertexIndex)->point());
      vertexIndex = cw(vertexIndex);
    }while(o == LEFT_TURN);

    if(o == COLLINEAR) {
      state = VERTEX_VERTEX;
      vertexIndex = ccw(vertexIndex);
    }
    else {
      state = VERTEX_EDGE;
    }
  }
  else {
    FaceHandle n = pos->neighbor(vertexIndex);
    int ni = n->index(pos);
    pos = n ;
    _Orientation o = triangulation->isInfinite(pos->vertex(ni)) ?
      COLLINEAR :
      triangulation->orientation(origin,target,pos->vertex(ni)->point());

    switch(o){
    case LEFT_TURN:
      state = EDGE_EDGE;
      vertexIndex = ccw(ni);
      break;
    case RIGHT_TURN:
      state = EDGE_EDGE;
      vertexIndex = cw(ni);
      break;
    default:
      state = EDGE_VERTEX;
      vertexIndex = ni;
    }
  }
}

template < class Triangulation >
inline
_TriangulationLineFaceCirculator2<Triangulation>&
_TriangulationLineFaceCirculator2<Triangulation>::
operator++()
{
  increment();
  return *this;
}

#endif //CGAL_TRIANGULATION_LINE_FACE_CIRCULATOR_2_H
