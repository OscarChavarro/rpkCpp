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

#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/constrainedDelaunay/_Triangulation2.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/constrainedDelaunay/internal/_TriangulationLineFaceCirculator2.h"

/**
 * Finds the first face with a turn around the vertex: it is the "rotary traversal" of section
 * [SHEW2015].3, and the initialization step of section [DEVI2002].3.1.
 */
_TriangulationLineFaceCirculator2::
_TriangulationLineFaceCirculator2(VertexHandle vRef,
                                  const Triangulation* trRef,
                                  const Point& dir)
  :posRef(NULL), triangulationRef(trRef), state(UNDEFINED), vertexIndex(0)
  // begin at the face incident to v, traversed by the ray from v to
  // dir
  // or null iterator
{
  origin=vRef->point();
  target=dir;

  // find a finite vertex to the left of the line
  // if there is no, the line_face_circulator is null
  FaceCirculator fc = triangulationRef->incidentFaces(vRef);
  FaceCirculator done(fc);
  int ic = fc->index(vRef);
  /// ARENA: vertex of the `_CompactContainer` of the triangulation; valid until it is erased.
  VertexHandle  vtRef= fc->vertex(cw(ic));
   while( triangulationRef->isInfinite(vtRef) ||
          triangulationRef->orientation(origin, target, vtRef->point()) != LEFT_TURN) {
    ++fc;
    ic = fc->index(vRef);
    vtRef= fc->vertex(cw(ic));
    if (fc == done) { triangulationRef=NULL; return;}
  }

  // now vt is finite and to the left of the line
  /// ARENA: vertex of the `_CompactContainer` of the triangulation; valid until it is erased.
  VertexHandle vrRef = fc-> vertex(ccw(ic));
  _Orientation pqr = RIGHT_TURN; // warning "pqr might be used uninitialized"
  while ( (!triangulationRef->isInfinite(vrRef)) &&
          (pqr = triangulationRef->orientation(origin, target, vrRef->point()))== LEFT_TURN ) {
    --fc;
    ic = fc->index(vRef);
    vrRef = fc-> vertex(ccw(ic));
  }

  // vr can be infinite or finite.
  // If finite [pqr] is COLLINEAR or RIGHT_TURN
  // reset vt and conclude.  vt is still finite and [pqt] still LEFT_TURN
  ic = fc->index(vRef);
  vtRef= fc->vertex(cw(ic));
  if (triangulationRef->isInfinite(vrRef)) {
    --fc;
    ic = fc->index(vRef);
    vrRef = fc->vertex(ccw(ic));
    pqr = triangulationRef->orientation(origin, target, vrRef->point());
    switch(pqr){
    case RIGHT_TURN:
    case COLLINEAR:
      ++fc;
      ic = fc->index(triangulationRef->infiniteVertex());
      posRef = fc;
      state = VERTEX_VERTEX;
      vertexIndex = ic;
      break;
    case LEFT_TURN:
     triangulationRef = NULL;
     break;
    }
  }
  else if (pqr == COLLINEAR) {
    posRef = fc;
    state = VERTEX_VERTEX;
    vertexIndex = ccw(ic);
   }
  else { // pqr==RIGHT_TURN
    posRef = fc;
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
void
_TriangulationLineFaceCirculator2::
increment()
{
  if(state == VERTEX_VERTEX || state == EDGE_VERTEX) {
    _Orientation o;
    do{
      /// ARENA: face of the `_CompactContainer` of the triangulation; valid until it is erased.
      FaceHandle nRef = posRef->neighbor(cw(vertexIndex));
      vertexIndex = nRef->index(posRef);
      posRef = nRef;
      if (posRef->vertex(vertexIndex) == triangulationRef->infiniteVertex()){
        o = COLLINEAR;
        vertexIndex = cw(vertexIndex);
        break;
      }
      o = triangulationRef->orientation(origin, target, posRef->vertex(vertexIndex)->point());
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
    /// ARENA: face of the `_CompactContainer` of the triangulation; valid until it is erased.
    FaceHandle nRef = posRef->neighbor(vertexIndex);
    int ni = nRef->index(posRef);
    posRef = nRef ;
    _Orientation o = triangulationRef->isInfinite(posRef->vertex(ni)) ?
      COLLINEAR :
      triangulationRef->orientation(origin,target,posRef->vertex(ni)->point());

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

_TriangulationLineFaceCirculator2&
_TriangulationLineFaceCirculator2::
operator++()
{
  increment();
  return *this;
}
