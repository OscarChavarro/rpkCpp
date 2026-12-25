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
  /// ARENA: vertex of the `_CompactContainer` of the triangulation; valid until it is erased.
  VertexHandle newvRef = createVertex();
  long reused = 0;

  /// ARENA: face of the `_CompactContainer` of the triangulation; valid until it is erased.
  FaceHandle fnRef = boundary.get(0).getFirst();
  int in = boundary.get(0).getSecond();
  fnRef->vertex(cw(in))->setFace(fnRef);
  /// ARENA: face of the `_CompactContainer` of the triangulation; valid until it is erased.
  FaceHandle firstFRef =  resetOrCreateFace(fnRef, in , newvRef, reusable, reused);
  /// ARENA: `previousFRef`, `nextFRef`: face of the `_CompactContainer` of the triangulation; valid
  /// until it is erased.
  FaceHandle previousFRef=firstFRef, nextFRef = firstFRef;

  for(long i = 1; i < boundary.size(); ++i) {
    fnRef = boundary.get(i).getFirst();
    in = boundary.get(i).getSecond();
    fnRef->vertex(cw(in))->setFace(fnRef);
    nextFRef = resetOrCreateFace(fnRef, in , newvRef, reusable, reused);
    setAdjacency(nextFRef, 1, previousFRef, 0);
    previousFRef=nextFRef;
  }

  setAdjacency(nextFRef, 0, firstFRef, 1);
  newvRef->setFace(firstFRef);
  return newvRef;
}

_TriangulationDataStructure2::FaceHandle
_TriangulationDataStructure2::
resetOrCreateFace(FaceHandle fnRef,
                  int in,
                  VertexHandle vRef,
                  const ArrayList<FaceHandle>& reusable,
                  long& reused)
{
  if (reused == reusable.size()) return createFace(fnRef, in, vRef);
  /// ARENA: face of the `_CompactContainer` of the triangulation; valid until it is erased.
  const FaceHandle fRef = reusable.get(reused);
  ++reused;
  fRef->setVertices(fnRef->vertex(cw(in)), fnRef->vertex(ccw(in)), vRef);
  fRef->setNeighbors((_DelaunayMeshFaceBase2 *)NULL,(_DelaunayMeshFaceBase2 *)NULL,fnRef);
  fnRef->setNeighbor(in, fRef);
  return fRef;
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
isEdge(VertexHandle vaRef, VertexHandle vbRef,
       FaceHandle &frRef,  int & i) const
// assume va is a vertex of t
// returns true (false) if the line segment ab is (is not) an edge of t
// if true is returned (fr,i) is the edge ab
// with face fr on the right of a->b
{
  /// ARENA: face of the `_CompactContainer` of the triangulation; valid until it is erased.
  FaceHandle fcRef = vaRef->face();
  /// ARENA: face of the `_CompactContainer` of the triangulation; valid until it is erased.
  FaceHandle startRef = fcRef;
  if (fcRef == NULL) return FALSE;
  int inda, indb;
  do {
    inda=fcRef->index(vaRef);
    indb = (dimension() == 2 ? cw(inda) : 1-inda);
    if(fcRef->vertex(indb) == vbRef) {
      frRef=fcRef;
      i = 3 - inda - indb; //works in dim 1 or 2
      return TRUE;
    }
    fcRef=fcRef->neighbor(indb); //turns ccw around va
  } while (fcRef != startRef);
  return FALSE;
}

/**
 * Replaces the edge (f,i) by the other diagonal of the quadrilateral that its two faces form. The
 * faces are reused, so it only changes their vertices and the adjacencies of section [BOIS2002].3.
 */
void
_TriangulationDataStructure2::
flip(FaceHandle fRef, int i)
{
  /// ARENA: face of the `_CompactContainer` of the triangulation; valid until it is erased.
  FaceHandle nRef  = fRef->neighbor(i);
  int ni = mirrorIndex(fRef,i); //ni = n->index(f);

  /// ARENA: vertex of the `_CompactContainer` of the triangulation; valid until it is erased.
  VertexHandle  vCwRef = fRef->vertex(cw(i));
  /// ARENA: vertex of the `_CompactContainer` of the triangulation; valid until it is erased.
  VertexHandle  vCcwRef = fRef->vertex(ccw(i));

  // bl == bottom left, tr == top right
  /// ARENA: face of the `_CompactContainer` of the triangulation; valid until it is erased.
  FaceHandle trRef = fRef->neighbor(ccw(i));
  int tri =  mirrorIndex(fRef,ccw(i));
  /// ARENA: face of the `_CompactContainer` of the triangulation; valid until it is erased.
  FaceHandle blRef = nRef->neighbor(ccw(ni));
  int bli =  mirrorIndex(nRef,ccw(ni));

  fRef->setVertex(cw(i), nRef->vertex(ni));
  nRef->setVertex(cw(ni), fRef->vertex(i));

  // update the neighborhood relations
  setAdjacency(fRef, i, blRef, bli);
  setAdjacency(fRef, ccw(i), nRef, ccw(ni));
  setAdjacency(nRef, ni, trRef, tri);

  if(vCwRef->face() == fRef) {
    vCwRef->setFace(nRef);
  }

  if(vCcwRef->face() == nRef) {
    vCcwRef->setFace(fRef);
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
insertInFace(FaceHandle fRef)
  // New vertex will replace f->vertex(0) in face f
{
  /// ARENA: vertex of the `_CompactContainer` of the triangulation; valid until it is erased.
  VertexHandle  vRef = createVertex();

  /// ARENA: vertex of the `_CompactContainer` of the triangulation; valid until it is erased.
  VertexHandle v0Ref = fRef->vertex(0);
  /// ARENA: vertex of the `_CompactContainer` of the triangulation; valid until it is erased.
  VertexHandle v2Ref = fRef->vertex(2);
  /// ARENA: vertex of the `_CompactContainer` of the triangulation; valid until it is erased.
  VertexHandle v1Ref = fRef->vertex(1);

  /// ARENA: face of the `_CompactContainer` of the triangulation; valid until it is erased.
  FaceHandle n1Ref = fRef->neighbor(1);
  /// ARENA: face of the `_CompactContainer` of the triangulation; valid until it is erased.
  FaceHandle n2Ref = fRef->neighbor(2);

  /// ARENA: face of the `_CompactContainer` of the triangulation; valid until it is erased.
  FaceHandle f1Ref = createFace(v0Ref, vRef, v2Ref, fRef, n1Ref, (FaceHandle)NULL);
  /// ARENA: face of the `_CompactContainer` of the triangulation; valid until it is erased.
  FaceHandle f2Ref = createFace(v0Ref, v1Ref, vRef, fRef, (FaceHandle)NULL, n2Ref);

  setAdjacency(f1Ref, 2, f2Ref, 1);
  if (n1Ref != NULL) {
    int i1 = mirrorIndex(fRef,1); //int i1 = n1->index(f);
    n1Ref->setNeighbor(i1,f1Ref);
  }
  if (n2Ref != NULL) {
    int i2 = mirrorIndex(fRef,2);//int i2 = n2->index(f);
    n2Ref->setNeighbor(i2,f2Ref);}

  fRef->setVertex(0, vRef);
  fRef->setNeighbor(1, f1Ref);
  fRef->setNeighbor(2, f2Ref);

  if( v0Ref->face() == fRef  ) {  v0Ref->setFace(f2Ref); }
  vRef->setFace(fRef);

  return vRef;
}

/** Divides in two each one of the faces of an edge (section [BOIS2002].2.1). */
_TriangulationDataStructure2::VertexHandle
_TriangulationDataStructure2::
insertInEdge(FaceHandle fRef, int i)
  //insert in the edge opposite to vertex i of face f
{
  if (dimension() == 1) {}
  if (dimension() == 2) {}
  /// ARENA: vertex of the `_CompactContainer` of the triangulation; valid until it is erased.
  VertexHandle vRef = NULL;
  if (dimension() == 1) {
    vRef = createVertex();
    /// ARENA: face of the `_CompactContainer` of the triangulation; valid until it is erased.
    FaceHandle ffRef = fRef->neighbor(0);
    /// ARENA: vertex of the `_CompactContainer` of the triangulation; valid until it is erased.
    VertexHandle vvRef = fRef->vertex(1);
    /// ARENA: face of the `_CompactContainer` of the triangulation; valid until it is erased.
    FaceHandle gRef = createFace(vRef,vvRef,(VertexHandle)NULL,ffRef, fRef, (FaceHandle)NULL);
    fRef->setVertex(1,vRef);fRef->setNeighbor(0,gRef);
    ffRef->setNeighbor(1,gRef);
    vRef->setFace(gRef);
    vvRef->setFace(ffRef);
  }

    else { //dimension() ==2
    /// ARENA: face of the `_CompactContainer` of the triangulation; valid until it is erased.
    FaceHandle nRef = fRef->neighbor(i);
    int in = mirrorIndex(fRef,i); //n->index(f);
    vRef = insertInFace(fRef);
    flip(nRef,in);
    }

  return vRef;
}

/**
 * Adds a vertex that increases the dimension of the triangulated sphere from section [BOIS2002].3:
 * each face is extended with the new vertex, and a copy of it with the infinite one. It handles in
 * the same way the first steps of an incremental construction and the collinear points.
 */
_TriangulationDataStructure2::VertexHandle
_TriangulationDataStructure2::
insertDimUp(VertexHandle wRef,  BOOLEAN orient)
{
  // the following function insert
  // a vertex  v which is outside the affine  hull of Tds
  // The triangulation will be starred from  v and w
  // ( geometrically w=  // the infinite vertex )
  // w=NULL for first and second insertions
  // orient governs the orientation of the resulting triangulation

  /// ARENA: vertex of the `_CompactContainer` of the triangulation; valid until it is erased.
  VertexHandle vRef = createVertex();
  setDimension( dimension() + 1);
  /// ARENA: face of the `_CompactContainer` of the triangulation; valid until it is erased.
  FaceHandle f1Ref = NULL;
  /// ARENA: face of the `_CompactContainer` of the triangulation; valid until it is erased.
  FaceHandle f2Ref = NULL;

  const int dim = dimension(); //it is the resulting dimension

  switch (dim) {
  case -1:
    f1Ref = createFace(vRef,(VertexHandle)NULL,(VertexHandle)NULL);
    vRef->setFace(f1Ref);
    break;
  case 0 :
    f1Ref = faceIteratorBaseBegin();
    f2Ref = createFace(vRef,(VertexHandle)NULL,(VertexHandle)NULL);
    setAdjacency(f1Ref, 0, f2Ref, 0);
    vRef->setFace(f2Ref);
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
      /// ARENA: `fRef`, `gRef`: face of the `_CompactContainer` of the triangulation; valid until
      /// it is erased.
      FaceHandle fRef = NULL, gRef = NULL;

      long k;
      for (k = 0; k < facesList.size(); ++k) {
        fRef = facesList.get(k);
        gRef = createFace(fRef->vertex(0),fRef->vertex(1),fRef->vertex(2),
                        fRef->neighbor(0),fRef->neighbor(1),fRef->neighbor(2));

        fRef->setVertex(dim,vRef);
        gRef->setVertex(dim,wRef);
        setAdjacency(fRef, dim, gRef, dim);
        if (fRef->hasVertex(wRef)) toDelete.add(gRef); // flat face to delete
      }

      for (k = 0; k < facesList.size(); ++k) {
        fRef = facesList.get(k);
        gRef = fRef->neighbor(dim);
        for(int j = 0; j < dim ; ++j) {
          gRef->setNeighbor(j, fRef->neighbor(j)->neighbor(dim));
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
        fRef = toDelete.get(k);
        int j ;
        if (fRef->vertex(0) == wRef) {j=0;}
        else {j=1;}
        f1Ref= fRef->neighbor(dim); i1= mirrorIndex(fRef,dim); //f1->index(f);
        f2Ref= fRef->neighbor(j); i2= mirrorIndex(fRef,j); //f2->index(f);
        setAdjacency(f1Ref, i1, f2Ref, i2);
        deleteFace(fRef);
      }

      vRef->setFace(facesList.get(0));
    }
    break;
  default:
    break;  }
  return vRef;
}

/**
 * Inverse of `insertDimUp`: the triangulated sphere loses a dimension when the vertex is removed
 * (section [BOIS2002].3).
 */
void
_TriangulationDataStructure2::
removeDimDown(VertexHandle vRef)
{
  /// ARENA: face of the `_CompactContainer` of the triangulation; valid until it is erased.
  FaceHandle fRef = NULL;
  switch( dimension()){
  case -1:
    deleteFace(vRef->face());
    break;
  case 0:
    fRef = vRef->face();
    fRef->neighbor(0)->setNeighbor(0,(_DelaunayMeshFaceBase2 *)NULL);
    deleteFace(vRef->face());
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
      if ( ! ib->hasVertex(vRef) ) { toDelete.add(ib);}
      else { toDowngrade.add(ib);}
    }

    int j;
    long k;
    for (k = 0; k < toDowngrade.size(); ++k) {
      fRef = toDowngrade.get(k); j = fRef->index(vRef);
      if (dimension() == 1) {
        if (j == 0)         fRef->reorient();
        fRef->setVertex(1,(_DelaunayMeshVertexBase2 *)NULL);
        fRef->setNeighbor(1, (_DelaunayMeshFaceBase2 *)NULL);
      }
      else { //dimension() == 2
        if (j == 0) fRef->cwPermute();
        else if(j == 1) fRef->ccwPermute();
        fRef->setVertex(2, (_DelaunayMeshVertexBase2 *)NULL);
        fRef->setNeighbor(2, (_DelaunayMeshFaceBase2 *)NULL);
      }
      fRef->vertex(0)->setFace(fRef);
    }

    for (k = 0; k < toDelete.size(); ++k) {
      deleteFace(toDelete.get(k));
    }
    }
  }
  deleteVertex(vRef);
  setDimension(dimension() -1);
  return;
}

void
_TriangulationDataStructure2::
remove1D(VertexHandle vRef)
{
  /// ARENA: face of the `_CompactContainer` of the triangulation; valid until it is erased.
  FaceHandle fRef = vRef->face();
  int i = fRef->index(vRef);
  if (i==0) {fRef = fRef->neighbor(1);}
  /// ARENA: face of the `_CompactContainer` of the triangulation; valid until it is erased.
  FaceHandle gRef= fRef->neighbor(0);
  fRef->setVertex(1, gRef->vertex(1));
  setAdjacency(fRef, 0, gRef->neighbor(0), 1);
  gRef->vertex(1)->setFace(fRef);
  deleteFace(gRef);
  deleteVertex(vRef);
  return;
}

void
_TriangulationDataStructure2::
removeSecond(VertexHandle vRef)
{
  removeDimDown(vRef);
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
createFace(FaceHandle f1Ref, int i1,
           FaceHandle f2Ref, int i2,
           FaceHandle f3Ref, int i3)
{
  /// ARENA: face of the `_CompactContainer` of the triangulation; valid until it is erased.
  FaceHandle newfRef = faces().emplace(Face(f1Ref->vertex(cw(i1)),
                                         f2Ref->vertex(cw(i2)),
                                         f3Ref->vertex(cw(i3)),
                                         f2Ref, f3Ref, f1Ref));
  f1Ref->setNeighbor(i1,newfRef);
  f2Ref->setNeighbor(i2,newfRef);
  f3Ref->setNeighbor(i3,newfRef);
  return newfRef;
}

_TriangulationDataStructure2::FaceHandle
_TriangulationDataStructure2::
createFace(FaceHandle f1Ref, int i1, FaceHandle f2Ref, int i2)
{
  /// ARENA: face of the `_CompactContainer` of the triangulation; valid until it is erased.
  FaceHandle newfRef = faces().emplace(Face(f1Ref->vertex(cw(i1)),
                                         f2Ref->vertex(cw(i2)),
                                         f2Ref->vertex(ccw(i2)),
                                         f2Ref, (FaceHandle)NULL, f1Ref));
  f1Ref->setNeighbor(i1,newfRef);
  f2Ref->setNeighbor(i2,newfRef);
  return newfRef;
}

_TriangulationDataStructure2::FaceHandle
_TriangulationDataStructure2::
createFace(FaceHandle f1Ref, int i1, VertexHandle vRef)
{
  /// ARENA: face of the `_CompactContainer` of the triangulation; valid until it is erased.
  FaceHandle newfRef = createFace();
  newfRef->setVertices(f1Ref->vertex(cw(i1)), f1Ref->vertex(ccw(i1)), vRef);
  newfRef->setNeighbors((_DelaunayMeshFaceBase2 *)NULL, (_DelaunayMeshFaceBase2 *)NULL, f1Ref);
  f1Ref->setNeighbor(i1,newfRef);
  return newfRef;
}

_TriangulationDataStructure2::FaceHandle
_TriangulationDataStructure2::
createFace(VertexHandle v1Ref, VertexHandle v2Ref, VertexHandle v3Ref)
{
  /// ARENA: face of the `_CompactContainer` of the triangulation; valid until it is erased.
  FaceHandle newfRef = faces().emplace(Face(v1Ref, v2Ref, v3Ref));
  return newfRef;
}

_TriangulationDataStructure2::FaceHandle
_TriangulationDataStructure2::
createFace(VertexHandle v1Ref, VertexHandle v2Ref, VertexHandle v3Ref,
           FaceHandle f1Ref, FaceHandle f2Ref, FaceHandle f3Ref)
{
  /// ARENA: face of the `_CompactContainer` of the triangulation; valid until it is erased.
  FaceHandle newfRef = faces().emplace(Face(v1Ref, v2Ref, v3Ref, f1Ref, f2Ref, f3Ref));

  return(newfRef);
}

void
_TriangulationDataStructure2::
setAdjacency(FaceHandle f0Ref, int i0, FaceHandle f1Ref, int i1) const
{
  f0Ref->setNeighbor(i0,f1Ref);
  f1Ref->setNeighbor(i1,f0Ref);
}

void
_TriangulationDataStructure2::
deleteFace(FaceHandle fRef)
{
  faces().erase(FaceIterator(fRef));
}

void
_TriangulationDataStructure2::
deleteVertex(VertexHandle vRef)
{
  vertices().erase(VertexIterator(vRef));
}
