// Copyright (c) 1997-2010  INRIA Sophia-Antipolis (France).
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
// [BOIS2002] Boissonnat, J.-D. et al. "Triangulations in CGAL". Computational
//     Geometry 22(1-3), 2002, pp. 5-19.

#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/triangulationDataStructure/_TriangulationDataStructure2.h"

_TriangulationDataStructure2::VertexHandle
_TriangulationDataStructure2::
starHole(const ArrayList<Edge>& boundary,
         const ArrayList<FaceHandle>& reusable)
{
  VertexHandle newv = createVertex();
  long reused = 0;

  FaceHandle fn = boundary.get(0).first;
  int in = boundary.get(0).second;
  fn->vertex(cw(in))->setFace(fn);
  FaceHandle firstF =  resetOrCreateFace(fn, in , newv, reusable, reused);
  FaceHandle previousF=firstF, nextF = firstF;

  for(long i = 1; i < boundary.size(); ++i) {
    fn = boundary.get(i).first;
    in = boundary.get(i).second;
    fn->vertex(cw(in))->setFace(fn);
    nextF = resetOrCreateFace(fn, in , newv, reusable, reused);
    setAdjacency(nextF, 1, previousF, 0);
    previousF=nextF;
  }

  setAdjacency(nextF, 0, firstF, 1);
  newv->setFace(firstF);
  return newv;
}

_TriangulationDataStructure2::FaceHandle
_TriangulationDataStructure2::
resetOrCreateFace(FaceHandle fn,
                  int in,
                  VertexHandle v,
                  const ArrayList<FaceHandle>& reusable,
                  long& reused)
{
  if (reused == reusable.size()) return createFace(fn, in, v);
  const FaceHandle f = reusable.get(reused);
  ++reused;
  f->setVertices(fn->vertex(cw(in)), fn->vertex(ccw(in)), v);
  f->setNeighbors((_DelaunayMeshFaceBase2 *)NULL,(_DelaunayMeshFaceBase2 *)NULL,fn);
  fn->setNeighbor(in, f);
  return f;
}

_TriangulationDataStructure2 ::
_TriangulationDataStructure2()
  : currentDimension(-2)
{ }

_TriangulationDataStructure2 ::
~_TriangulationDataStructure2()
{
  clear();
}

void
_TriangulationDataStructure2::
clear()
{
  faces().clear();
  vertices().clear();
  setDimension(-2);
  return;
}

//ACCESS FUNCTIONS
BOOLEAN
_TriangulationDataStructure2::
isEdge(VertexHandle va, VertexHandle vb,
       FaceHandle &fr,  int & i) const
// assume va is a vertex of t
// returns true (false) if the line segment ab is (is not) an edge of t
// if true is returned (fr,i) is the edge ab
// with face fr on the right of a->b
{
  FaceHandle fc = va->face();
  FaceHandle start = fc;
  if (fc == NULL) return FALSE;
  int inda, indb;
  do {
    inda=fc->index(va);
    indb = (dimension() == 2 ? cw(inda) : 1-inda);
    if(fc->vertex(indb) == vb) {
      fr=fc;
      i = 3 - inda - indb; //works in dim 1 or 2
      return TRUE;
    }
    fc=fc->neighbor(indb); //turns ccw around va
  } while (fc != start);
  return FALSE;
}

/**
 * Replaces the edge (f,i) by the other diagonal of the quadrilateral that its two faces form. The
 * faces are reused, so it only changes their vertices and the adjacencies of section [BOIS2002].3.
 */
void
_TriangulationDataStructure2::
flip(FaceHandle f, int i)
{
  FaceHandle n  = f->neighbor(i);
  int ni = mirrorIndex(f,i); //ni = n->index(f);

  VertexHandle  vCw = f->vertex(cw(i));
  VertexHandle  vCcw = f->vertex(ccw(i));

  // bl == bottom left, tr == top right
  FaceHandle tr = f->neighbor(ccw(i));
  int tri =  mirrorIndex(f,ccw(i));
  FaceHandle bl = n->neighbor(ccw(ni));
  int bli =  mirrorIndex(n,ccw(ni));

  f->setVertex(cw(i), n->vertex(ni));
  n->setVertex(cw(ni), f->vertex(i));

  // update the neighborhood relations
  setAdjacency(f, i, bl, bli);
  setAdjacency(f, ccw(i), n, ccw(ni));
  setAdjacency(n, ni, tr, tri);

  if(vCw->face() == f) {
    vCw->setFace(n);
  }

  if(vCcw->face() == n) {
    vCcw->setFace(f);
  }
}

_TriangulationDataStructure2::VertexHandle
_TriangulationDataStructure2::
insertFirst( )
{
  return insertDimUp();
}

_TriangulationDataStructure2::VertexHandle
_TriangulationDataStructure2::
insertSecond()
{
  return insertDimUp();
}

/** Divides a face in three, joining its vertices with a new one (section [BOIS2002].2.1). */
_TriangulationDataStructure2::VertexHandle
_TriangulationDataStructure2::
insertInFace(FaceHandle f)
  // New vertex will replace f->vertex(0) in face f
{
  VertexHandle  v = createVertex();

  VertexHandle v0 = f->vertex(0);
  VertexHandle v2 = f->vertex(2);
  VertexHandle v1 = f->vertex(1);

  FaceHandle n1 = f->neighbor(1);
  FaceHandle n2 = f->neighbor(2);

  FaceHandle f1 = createFace(v0, v, v2, f, n1, (FaceHandle)NULL);
  FaceHandle f2 = createFace(v0, v1, v, f, (FaceHandle)NULL, n2);

  setAdjacency(f1, 2, f2, 1);
  if (n1 != NULL) {
    int i1 = mirrorIndex(f,1); //int i1 = n1->index(f);
    n1->setNeighbor(i1,f1);
  }
  if (n2 != NULL) {
    int i2 = mirrorIndex(f,2);//int i2 = n2->index(f);
    n2->setNeighbor(i2,f2);}

  f->setVertex(0, v);
  f->setNeighbor(1, f1);
  f->setNeighbor(2, f2);

  if( v0->face() == f  ) {  v0->setFace(f2); }
  v->setFace(f);

  return v;
}

/** Divides in two each one of the faces of an edge (section [BOIS2002].2.1). */
_TriangulationDataStructure2::VertexHandle
_TriangulationDataStructure2::
insertInEdge(FaceHandle f, int i)
  //insert in the edge opposite to vertex i of face f
{
  if (dimension() == 1) {}
  if (dimension() == 2) {}
  VertexHandle v = NULL;
  if (dimension() == 1) {
    v = createVertex();
    FaceHandle ff = f->neighbor(0);
    VertexHandle vv = f->vertex(1);
    FaceHandle g = createFace(v,vv,(VertexHandle)NULL,ff, f, (FaceHandle)NULL);
    f->setVertex(1,v);f->setNeighbor(0,g);
    ff->setNeighbor(1,g);
    v->setFace(g);
    vv->setFace(ff);
  }

    else { //dimension() ==2
    FaceHandle n = f->neighbor(i);
    int in = mirrorIndex(f,i); //n->index(f);
    v = insertInFace(f);
    flip(n,in);
    }

  return v;
}

/**
 * Adds a vertex that increases the dimension of the triangulated sphere from section [BOIS2002].3:
 * each face is extended with the new vertex, and a copy of it with the infinite one. It handles in
 * the same way the first steps of an incremental construction and the collinear points.
 */
_TriangulationDataStructure2::VertexHandle
_TriangulationDataStructure2::
insertDimUp(VertexHandle w,  BOOLEAN orient)
{
  // the following function insert
  // a vertex  v which is outside the affine  hull of Tds
  // The triangulation will be starred from  v and w
  // ( geometrically w=  // the infinite vertex )
  // w=NULL for first and second insertions
  // orient governs the orientation of the resulting triangulation

  VertexHandle v = createVertex();
  setDimension( dimension() + 1);
  FaceHandle f1 = NULL;
  FaceHandle f2 = NULL;

  const int dim = dimension(); //it is the resulting dimension

  switch (dim) {
  case -1:
    f1 = createFace(v,(VertexHandle)NULL,(VertexHandle)NULL);
    v->setFace(f1);
    break;
  case 0 :
    f1 = faceIteratorBaseBegin();
    f2 = createFace(v,(VertexHandle)NULL,(VertexHandle)NULL);
    setAdjacency(f1, 0, f2, 0);
    v->setFace(f2);
    break;
  case 1 :
  case 2 :
    {
      ArrayList<FaceHandle> facesList;
      FaceIterator ib= faceIteratorBaseBegin();
      FaceIterator ibEnd = faceIteratorBaseEnd();
      for (; ib != ibEnd ; ++ib){
        facesList.add(ib);
      }

      ArrayList<FaceHandle>  toDelete;
      FaceHandle f = NULL, g = NULL;

      long k;
      for (k = 0; k < facesList.size(); ++k) {
        f = facesList.get(k);
        g = createFace(f->vertex(0),f->vertex(1),f->vertex(2),
                        f->neighbor(0),f->neighbor(1),f->neighbor(2));

        f->setVertex(dim,v);
        g->setVertex(dim,w);
        setAdjacency(f, dim, g, dim);
        if (f->hasVertex(w)) toDelete.add(g); // flat face to delete
      }

      for (k = 0; k < facesList.size(); ++k) {
        f = facesList.get(k);
        g = f->neighbor(dim);
        for(int j = 0; j < dim ; ++j) {
          g->setNeighbor(j, f->neighbor(j)->neighbor(dim));
        }
      }

      // couldn't unify the code for reorientation matter
      if (dim == 1){
        if (orient) {
          facesList.get(0)->reorient(); facesList.get(1)->neighbor(1)->reorient();
        }
        else {
          facesList.get(0)->neighbor(1)->reorient(); facesList.get(1)->reorient();
        }
      }
      else { // dimension == 2
        for (long k = 0; k < facesList.size(); ++k) {
          if (orient) {facesList.get(k)->neighbor(2)->reorient();}
          else { facesList.get(k)->reorient();}
        }
      }

      int i1, i2;
      for (k = 0; k < toDelete.size(); ++k) {
        f = toDelete.get(k);
        int j ;
        if (f->vertex(0) == w) {j=0;}
        else {j=1;}
        f1= f->neighbor(dim); i1= mirrorIndex(f,dim); //f1->index(f);
        f2= f->neighbor(j); i2= mirrorIndex(f,j); //f2->index(f);
        setAdjacency(f1, i1, f2, i2);
        deleteFace(f);
      }

      v->setFace(facesList.get(0));
    }
    break;
  default:
    break;  }
  return v;
}

/**
 * Inverse of `insertDimUp`: the triangulated sphere loses a dimension when the vertex is removed
 * (section [BOIS2002].3).
 */
void
_TriangulationDataStructure2::
removeDimDown(VertexHandle v)
{
  FaceHandle f = NULL;
  switch( dimension()){
  case -1:
    deleteFace(v->face());
    break;
  case 0:
    f = v->face();
    f->neighbor(0)->setNeighbor(0,(_DelaunayMeshFaceBase2 *)NULL);
    deleteFace(v->face());
    break;
  case 1:
  case 2: {
//  CGAL_precondition (
//           (dimension() == 1 &&  numberOfVertices() == 3) ||
//           (dimension() == 2 && numberOfVertices() > 3) );
    // the faces incident to v are down graded one dimension
    // the other faces are deleted
    ArrayList<FaceHandle> toDelete;
    ArrayList<FaceHandle> toDowngrade;
    FaceIterator ib = faceIteratorBaseBegin();
    for( ; ib != faceIteratorBaseEnd(); ++ib ){
      if ( ! ib->hasVertex(v) ) { toDelete.add(ib);}
      else { toDowngrade.add(ib);}
    }

    int j;
    long k;
    for (k = 0; k < toDowngrade.size(); ++k) {
      f = toDowngrade.get(k); j = f->index(v);
      if (dimension() == 1) {
        if (j == 0)         f->reorient();
        f->setVertex(1,(_DelaunayMeshVertexBase2 *)NULL);
        f->setNeighbor(1, (_DelaunayMeshFaceBase2 *)NULL);
      }
      else { //dimension() == 2
        if (j == 0) f->cwPermute();
        else if(j == 1) f->ccwPermute();
        f->setVertex(2, (_DelaunayMeshVertexBase2 *)NULL);
        f->setNeighbor(2, (_DelaunayMeshFaceBase2 *)NULL);
      }
      f->vertex(0)->setFace(f);
    }

    for (k = 0; k < toDelete.size(); ++k) {
      deleteFace(toDelete.get(k));
    }
    }
  }
  deleteVertex(v);
  setDimension(dimension() -1);
  return;
}

void
_TriangulationDataStructure2::
remove1D(VertexHandle v)
{
  FaceHandle f = v->face();
  int i = f->index(v);
  if (i==0) {f = f->neighbor(1);}
  FaceHandle g= f->neighbor(0);
  f->setVertex(1, g->vertex(1));
  setAdjacency(f, 0, g->neighbor(0), 1);
  g->vertex(1)->setFace(f);
  deleteFace(g);
  deleteVertex(v);
  return;
}

void
_TriangulationDataStructure2::
removeSecond(VertexHandle v)
{
  removeDimDown(v);
  return;
}

_TriangulationDataStructure2::VertexHandle
_TriangulationDataStructure2::
createVertex()
{
  return vertices().emplace(Vertex());
}

_TriangulationDataStructure2::FaceHandle
_TriangulationDataStructure2::
createFace()
{
  return faces().emplace(Face());
}

_TriangulationDataStructure2::FaceHandle
_TriangulationDataStructure2::
createFace(FaceHandle f1, int i1,
           FaceHandle f2, int i2,
           FaceHandle f3, int i3)
{
  FaceHandle newf = faces().emplace(Face(f1->vertex(cw(i1)),
                                         f2->vertex(cw(i2)),
                                         f3->vertex(cw(i3)),
                                         f2, f3, f1));
  f1->setNeighbor(i1,newf);
  f2->setNeighbor(i2,newf);
  f3->setNeighbor(i3,newf);
  return newf;
}

_TriangulationDataStructure2::FaceHandle
_TriangulationDataStructure2::
createFace(FaceHandle f1, int i1, FaceHandle f2, int i2)
{
  FaceHandle newf = faces().emplace(Face(f1->vertex(cw(i1)),
                                         f2->vertex(cw(i2)),
                                         f2->vertex(ccw(i2)),
                                         f2, (FaceHandle)NULL, f1));
  f1->setNeighbor(i1,newf);
  f2->setNeighbor(i2,newf);
  return newf;
}

_TriangulationDataStructure2::FaceHandle
_TriangulationDataStructure2::
createFace(FaceHandle f1, int i1, VertexHandle v)
{
  FaceHandle newf = createFace();
  newf->setVertices(f1->vertex(cw(i1)), f1->vertex(ccw(i1)), v);
  newf->setNeighbors((_DelaunayMeshFaceBase2 *)NULL, (_DelaunayMeshFaceBase2 *)NULL, f1);
  f1->setNeighbor(i1,newf);
  return newf;
}

_TriangulationDataStructure2::FaceHandle
_TriangulationDataStructure2::
createFace(VertexHandle v1, VertexHandle v2, VertexHandle v3)
{
  FaceHandle newf = faces().emplace(Face(v1, v2, v3));
  return newf;
}

_TriangulationDataStructure2::FaceHandle
_TriangulationDataStructure2::
createFace(VertexHandle v1, VertexHandle v2, VertexHandle v3,
           FaceHandle f1, FaceHandle f2, FaceHandle f3)
{
  FaceHandle newf = faces().emplace(Face(v1, v2, v3, f1, f2, f3));

  return(newf);
}

void
_TriangulationDataStructure2::
setAdjacency(FaceHandle f0, int i0, FaceHandle f1, int i1) const
{
  f0->setNeighbor(i0,f1);
  f1->setNeighbor(i1,f0);
}

void
_TriangulationDataStructure2::
deleteFace(FaceHandle f)
{
  faces().erase(FaceIterator(f));
}

void
_TriangulationDataStructure2::
deleteVertex(VertexHandle v)
{
  vertices().erase(VertexIterator(v));
}
