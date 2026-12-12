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

#ifndef CGAL_TRIANGULATION_DATA_STRUCTURE_2_H
#define CGAL_TRIANGULATION_DATA_STRUCTURE_2_H

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/triangulationDataStructure/_CompactContainer.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/triangulationDataStructure/_FilterIterator.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/triangulationDataStructure/_HandlePair.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/triangulationDataStructure/_TriangulationDsFaceBase2.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/triangulationDataStructure/_TriangulationDsVertexBase2.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/triangulationDataStructure/_TriangulationDsIterators2.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/triangulationDataStructure/_TriangulationDsCirculators2.h"

/**
 * Combinatorial part of the triangulations: the triangulation data structure of section
 * [BOIS2002].4.1, that is the container of the faces and the vertices, and has all the operations
 * that do not depend on the positions. It is the middle layer of section [BOIS2002].4.2 (figure
 * [BOIS2002].3): its faces and vertices derive from the base classes `Fb` and `Vb`.
 *
 * The representation is the one of section [BOIS2002].3, based on faces and vertices:
 * - A face has its three vertices and its three neighbors, both in counterclockwise order. The
 *   neighbor i is opposite to the vertex i (figure [BOIS2002].2).
 * - A vertex has one of its incident faces. The circulators reach the others from it.
 * - The edges are implicit. An `Edge` (f,i) is the one opposite to the vertex i in the face f, so
 *   each edge has two names. `mirrorEdge` converts one to the other.
 *
 * The faces are always a triangulated sphere, because the triangulations add an infinite vertex
 * (figure [BOIS2002].1). It is also true for `dimension()` 1 and 0, where the faces only use their
 * two first vertices or the first one, and for -1, with a single vertex.
 */
template < class Vb = _TriangulationDsVertexBase2<>,
           class Fb = _TriangulationDsFaceBase2<> >
class _TriangulationDataStructure2
  :public _TriangulationCwCcw2
{
  typedef _TriangulationDataStructure2<Vb,Fb>  Tds;

  typedef typename Vb::template RebindTDS<Tds>::Other  VertexBase;
  typedef typename Fb::template RebindTDS<Tds>::Other  FaceBase;

public:

  typedef VertexBase                                Vertex;
  typedef FaceBase                                  Face;

  typedef _CompactContainer<Face>                    FaceRange;
  typedef _CompactContainer<Vertex>                  VertexRange;

  typedef typename FaceRange::iterator              FaceIterator;
  typedef typename VertexRange::iterator            VertexIterator;
  typedef _TriangulationDsEdgeIterator2<Tds>      EdgeIterator;

  typedef _TriangulationDsFaceCirculator2<Tds>    FaceCirculator;
  typedef _TriangulationDsEdgeCirculator2<Tds>    EdgeCirculator;

  typedef VertexIterator                            VertexHandle;
  typedef FaceIterator                              FaceHandle;
  typedef _HandlePair<FaceHandle, int>               Edge;

  typedef _IteratorRange<_HandleIterator<FaceIterator, FaceHandle> >   FaceHandles;

protected:
  int currentDimension;
  FaceRange   faceContainer;
  VertexRange vertexContainer;

  //CREATORS - DESTRUCTORS
public:
  _TriangulationDataStructure2();

  ~_TriangulationDataStructure2();

  //ACCESS FUNCTIONS
  // We need the const_cast<>s because TDS is not const-correct.
  FaceRange& faces()             { return faceContainer;}
  FaceRange& faces() const
    { return  const_cast<Tds*>(this)->faceContainer;}
  VertexRange& vertices()         {return vertexContainer;}
  VertexRange& vertices() const
    {return  const_cast<Tds*>(this)->vertexContainer;}

  int  dimension() const { return currentDimension;  }
  long numberOfVertices() const {return vertices().size();}

  bool isEdge(VertexHandle va, VertexHandle vb,
              FaceHandle& fr,  int& i) const;

  // ITERATORS AND CIRCULATORS
public:
// The faceIteratorBaseBegin  gives the possibility to iterate over all
// faces in the container  independently of the dimension.
  // public for the need of file_output() of Constrained triangulation
  // should be made private later

  FaceIterator faceIteratorBaseBegin() const    {
    return faces().begin();
  }
  FaceIterator faceIteratorBaseEnd() const    {
    return faces().end();
  }

public:
  FaceIterator facesBegin() const {
    if (dimension() < 2) return facesEnd();
    return faces().begin();
  }

  FaceIterator facesEnd() const {
    return faces().end();
  }

  FaceHandles faceHandles() const {
    return handleRange<FaceHandle>(facesBegin(), facesEnd());
  }

  VertexIterator verticesBegin() const  {
    return vertices().begin();
  }

  VertexIterator verticesEnd() const {
    return vertices().end();
  }

  EdgeIterator edgesBegin() const {
    return EdgeIterator(this);
  }

  EdgeIterator edgesEnd() const {
    return EdgeIterator(this,1);
  }

  FaceCirculator incidentFaces(VertexHandle v,
                               FaceHandle f =  FaceHandle()) const{
    return FaceCirculator(v,f);
  }

  EdgeCirculator incidentEdges(VertexHandle v,
                               FaceHandle f = FaceHandle()) const{
    return EdgeCirculator(v,f);
  }

  VertexHandle
  mirrorVertex(FaceHandle f, int i) const
  {
  return f->neighbor(i)->vertex(mirrorIndex(f,i));
  }

  int
  mirrorIndex(FaceHandle f, int i) const
  {
    // return the index of opposite vertex in neighbor(i);
    if (f->dimension() == 1) {
      const int j = f->neighbor(i)->index(f->vertex((i==0) ? 1 : 0));
      return (j==0) ? 1 : 0;
    }
    return ccw( f->neighbor(i)->index(f->vertex(ccw(i))));
  }

  Edge
  mirrorEdge(const Edge e) const
  {
    return Edge(e.first->neighbor(e.second),
                mirrorIndex(e.first,  e.second));
  }

  // MODIFY
  void flip(FaceHandle f, int i);

  VertexHandle insertFirst();
  VertexHandle insertSecond();
  VertexHandle insertInFace(FaceHandle f);
  VertexHandle insertInEdge(FaceHandle f, int i);
  VertexHandle insertDimUp(VertexHandle w = VertexHandle(),
                           bool orient=true);

  void remove1D(VertexHandle v);

  void removeSecond(VertexHandle v);
  void removeDimDown(VertexHandle v);

  VertexHandle createVertex();
  FaceHandle createFace();

 FaceHandle createFace(FaceHandle f1, int i1,
                       FaceHandle f2, int i2,
                       FaceHandle f3, int i3);
  FaceHandle createFace(FaceHandle f1, int i1,
                        FaceHandle f2, int i2);
  FaceHandle createFace(FaceHandle f1, int i1, VertexHandle v);
  FaceHandle createFace(VertexHandle v1,
                        VertexHandle v2,
                        VertexHandle v3);
  FaceHandle createFace(VertexHandle v1,
                        VertexHandle v2,
                        VertexHandle v3,
                        FaceHandle f1,
                        FaceHandle f2,
                        FaceHandle f3);

  void setAdjacency(FaceHandle f0, int i0, FaceHandle f1, int i1) const;

  void deleteFace(FaceHandle);
  void deleteVertex(VertexHandle);

  // split and join operations

 public:

  // HELPING

public:
  void clear();

  // SETTING (had to make them public for use in remove from Triangulations)
  void setDimension (int n) {currentDimension = n ;}

public:

  // Last step of the Bowyer-Watson algorithm (see _ConstrainedDelaunayTriangulation2):
  // creates a new vertex
  // and stars from it
  // the hole described by the list boundary
  // reusing the faces in the list reusable
  // the triangulation is assumed to have dim=2
  // the hole is supposed to be ccw oriented
  VertexHandle starHole(const java::ArrayList<Edge>& boundary,
                        const java::ArrayList<FaceHandle>& reusable)
  {
    VertexHandle newv = createVertex();
    long reused = 0;

    FaceHandle fn = boundary.get(0).first;
    int in = boundary.get(0).second;
    fn->vertex(cw(in))->setFace(fn);
    FaceHandle firstF =  resetOrCreateFace(fn, in , newv, reusable, reused);
    FaceHandle previousF=firstF, nextF;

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

private:
  FaceHandle  resetOrCreateFace(FaceHandle fn,
                                int in,
                                VertexHandle v,
                                const java::ArrayList<FaceHandle>& reusable,
                                long& reused)
  {
    if (reused == reusable.size()) return createFace(fn, in, v);
    const FaceHandle f = reusable.get(reused);
    ++reused;
    f->setVertices(fn->vertex(cw(in)), fn->vertex(ccw(in)), v);
    f->setNeighbors(FaceHandle(),FaceHandle(),fn);
    fn->setNeighbor(in, f);
    return f;
  }
};

template < class Vb, class Fb>
_TriangulationDataStructure2<Vb,Fb> ::
_TriangulationDataStructure2()
  : currentDimension(-2)
{ }

template < class Vb, class Fb>
_TriangulationDataStructure2<Vb,Fb> ::
~_TriangulationDataStructure2()
{
  clear();
}

template <  class Vb, class Fb>
void
_TriangulationDataStructure2<Vb,Fb>::
clear()
{
  faces().clear();
  vertices().clear();
  setDimension(-2);
  return;
}

//ACCESS FUNCTIONS
template <class Vb, class Fb>
bool
_TriangulationDataStructure2<Vb,Fb>::
isEdge(VertexHandle va, VertexHandle vb,
       FaceHandle &fr,  int & i) const
// assume va is a vertex of t
// returns true (false) if the line segment ab is (is not) an edge of t
// if true is returned (fr,i) is the edge ab
// with face fr on the right of a->b
{
  FaceHandle fc = va->face();
  FaceHandle start = fc;
  if (fc == FaceHandle()) return false;
  int inda, indb;
  do {
    inda=fc->index(va);
    indb = (dimension() == 2 ? cw(inda) : 1-inda);
    if(fc->vertex(indb) == vb) {
      fr=fc;
      i = 3 - inda - indb; //works in dim 1 or 2
      return true;
    }
    fc=fc->neighbor(indb); //turns ccw around va
  } while (fc != start);
  return false;
}

/**
 * Replaces the edge (f,i) by the other diagonal of the quadrilateral that its two faces form. The
 * faces are reused, so it only changes their vertices and the adjacencies of section [BOIS2002].3.
 */
template <class Vb, class Fb>
void
_TriangulationDataStructure2<Vb,Fb>::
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

template < class Vb, class Fb>
typename _TriangulationDataStructure2<Vb,Fb>::VertexHandle
_TriangulationDataStructure2<Vb,Fb>::
insertFirst( )
{
  return insertDimUp();
}

template < class Vb, class Fb>
typename _TriangulationDataStructure2<Vb,Fb>::VertexHandle
_TriangulationDataStructure2<Vb,Fb>::
insertSecond()
{
  return insertDimUp();
}

/** Divides a face in three, joining its vertices with a new one (section [BOIS2002].2.1). */
template <  class Vb, class Fb>
typename _TriangulationDataStructure2<Vb,Fb>::VertexHandle
_TriangulationDataStructure2<Vb,Fb>::
insertInFace(FaceHandle f)
  // New vertex will replace f->vertex(0) in face f
{
  VertexHandle  v = createVertex();

  VertexHandle v0 = f->vertex(0);
  VertexHandle v2 = f->vertex(2);
  VertexHandle v1 = f->vertex(1);

  FaceHandle n1 = f->neighbor(1);
  FaceHandle n2 = f->neighbor(2);

  FaceHandle f1 = createFace(v0, v, v2, f, n1, FaceHandle());
  FaceHandle f2 = createFace(v0, v1, v, f, FaceHandle(), n2);

  setAdjacency(f1, 2, f2, 1);
  if (n1 != FaceHandle()) {
    int i1 = mirrorIndex(f,1); //int i1 = n1->index(f);
    n1->setNeighbor(i1,f1);
  }
  if (n2 != FaceHandle()) {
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
template <  class Vb, class Fb>
typename _TriangulationDataStructure2<Vb,Fb>::VertexHandle
_TriangulationDataStructure2<Vb,Fb>::
insertInEdge(FaceHandle f, int i)
  //insert in the edge opposite to vertex i of face f
{
  if (dimension() == 1) {}
  if (dimension() == 2) {}
  VertexHandle v;
  if (dimension() == 1) {
    v = createVertex();
    FaceHandle ff = f->neighbor(0);
    VertexHandle vv = f->vertex(1);
    FaceHandle g = createFace(v,vv,VertexHandle(),ff, f, FaceHandle());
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
template <  class Vb, class Fb>
typename _TriangulationDataStructure2<Vb,Fb>::VertexHandle
_TriangulationDataStructure2<Vb,Fb>::
insertDimUp(VertexHandle w,  bool orient)
{
  // the following function insert
  // a vertex  v which is outside the affine  hull of Tds
  // The triangulation will be starred from  v and w
  // ( geometrically w=  // the infinite vertex )
  // w=nullptr for first and second insertions
  // orient governs the orientation of the resulting triangulation

  VertexHandle v = createVertex();
  setDimension( dimension() + 1);
  FaceHandle f1;
  FaceHandle f2;

  const int dim = dimension(); //it is the resulting dimension

  switch (dim) {
  case -1:
    f1 = createFace(v,VertexHandle(),VertexHandle());
    v->setFace(f1);
    break;
  case 0 :
    f1 = faceIteratorBaseBegin();
    f2 = createFace(v,VertexHandle(),VertexHandle());
    setAdjacency(f1, 0, f2, 0);
    v->setFace(f2);
    break;
  case 1 :
  case 2 :
    {
      java::ArrayList<FaceHandle> facesList;
      FaceIterator ib= faceIteratorBaseBegin();
      FaceIterator ibEnd = faceIteratorBaseEnd();
      for (; ib != ibEnd ; ++ib){
        facesList.add(ib);
      }

      java::ArrayList<FaceHandle>  toDelete;
      FaceHandle f, g;

      for (long k = 0; k < facesList.size(); ++k) {
        f = facesList.get(k);
        g = createFace(f->vertex(0),f->vertex(1),f->vertex(2),
                        f->neighbor(0),f->neighbor(1),f->neighbor(2));

        f->setVertex(dim,v);
        g->setVertex(dim,w);
        setAdjacency(f, dim, g, dim);
        if (f->hasVertex(w)) toDelete.add(g); // flat face to delete
      }

      for (long k = 0; k < facesList.size(); ++k) {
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
      for (long k = 0; k < toDelete.size(); ++k) {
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
template <class Vb, class Fb>
void
_TriangulationDataStructure2<Vb,Fb>::
removeDimDown(VertexHandle v)
{
  FaceHandle f;
  switch( dimension()){
  case -1:
    deleteFace(v->face());
    break;
  case 0:
    f = v->face();
    f->neighbor(0)->setNeighbor(0,FaceHandle());
    deleteFace(v->face());
    break;
  case 1:
  case 2:
//  CGAL_precondition (
//           (dimension() == 1 &&  numberOfVertices() == 3) ||
//           (dimension() == 2 && numberOfVertices() > 3) );
    // the faces incident to v are down graded one dimension
    // the other faces are deleted
    java::ArrayList<FaceHandle> toDelete;
    java::ArrayList<FaceHandle> toDowngrade;
    FaceIterator ib = faceIteratorBaseBegin();
    for( ; ib != faceIteratorBaseEnd(); ++ib ){
      if ( ! ib->hasVertex(v) ) { toDelete.add(ib);}
      else { toDowngrade.add(ib);}
    }

    int j;
    for (long k = 0; k < toDowngrade.size(); ++k) {
      f = toDowngrade.get(k); j = f->index(v);
      if (dimension() == 1) {
        if (j == 0)         f->reorient();
        f->setVertex(1,VertexHandle());
        f->setNeighbor(1, FaceHandle());
      }
      else { //dimension() == 2
        if (j == 0) f->cwPermute();
        else if(j == 1) f->ccwPermute();
        f->setVertex(2, VertexHandle());
        f->setNeighbor(2, FaceHandle());
      }
      f->vertex(0)->setFace(f);
    }

    for (long k = 0; k < toDelete.size(); ++k) {
      deleteFace(toDelete.get(k));
    }
  }
  deleteVertex(v);
  setDimension(dimension() -1);
  return;
}

template <  class Vb, class Fb>
void
_TriangulationDataStructure2<Vb,Fb>::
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

template <class Vb, class Fb>
inline void
_TriangulationDataStructure2<Vb,Fb>::
removeSecond(VertexHandle v)
{
  removeDimDown(v);
  return;
}

template <class Vb, class Fb>
inline
typename _TriangulationDataStructure2<Vb,Fb>::VertexHandle
_TriangulationDataStructure2<Vb,Fb>::
createVertex()
{
  return vertices().emplace();
}

template <class Vb, class Fb>
typename _TriangulationDataStructure2<Vb,Fb>::FaceHandle
_TriangulationDataStructure2<Vb,Fb>::
createFace()
{
  return faces().emplace();
}

template <class Vb, class Fb>
typename _TriangulationDataStructure2<Vb,Fb>::FaceHandle
_TriangulationDataStructure2<Vb,Fb>::
createFace(FaceHandle f1, int i1,
           FaceHandle f2, int i2,
           FaceHandle f3, int i3)
{
  FaceHandle newf = faces().emplace(f1->vertex(cw(i1)),
                                              f2->vertex(cw(i2)),
                                              f3->vertex(cw(i3)),
                                              f2, f3, f1);
  f1->setNeighbor(i1,newf);
  f2->setNeighbor(i2,newf);
  f3->setNeighbor(i3,newf);
  return newf;
}

template <class Vb, class Fb>
typename _TriangulationDataStructure2<Vb,Fb>::FaceHandle
_TriangulationDataStructure2<Vb,Fb>::
createFace(FaceHandle f1, int i1, FaceHandle f2, int i2)
{
  FaceHandle newf = faces().emplace(f1->vertex(cw(i1)),
                                              f2->vertex(cw(i2)),
                                              f2->vertex(ccw(i2)),
                                              f2, FaceHandle(), f1);
  f1->setNeighbor(i1,newf);
  f2->setNeighbor(i2,newf);
  return newf;
}

template <class Vb, class Fb>
typename _TriangulationDataStructure2<Vb,Fb>::FaceHandle
_TriangulationDataStructure2<Vb,Fb>::
createFace(FaceHandle f1, int i1, VertexHandle v)
{
  FaceHandle newf = createFace();
  newf->setVertices(f1->vertex(cw(i1)), f1->vertex(ccw(i1)), v);
  newf->setNeighbors(FaceHandle(), FaceHandle(), f1);
  f1->setNeighbor(i1,newf);
  return newf;
}

template <class Vb, class Fb>
typename _TriangulationDataStructure2<Vb,Fb>::FaceHandle
_TriangulationDataStructure2<Vb,Fb>::
createFace(VertexHandle v1, VertexHandle v2, VertexHandle v3)
{
  FaceHandle newf = faces().emplace(v1, v2, v3);
  return newf;
}

template <class Vb, class Fb>
typename _TriangulationDataStructure2<Vb,Fb>::FaceHandle
_TriangulationDataStructure2<Vb,Fb>::
createFace(VertexHandle v1, VertexHandle v2, VertexHandle v3,
           FaceHandle f1, FaceHandle f2, FaceHandle f3)
{
  FaceHandle newf = faces().emplace(v1, v2, v3, f1, f2, f3);

  return(newf);
}

template <class Vb, class Fb>
inline void
_TriangulationDataStructure2<Vb,Fb>::
setAdjacency(FaceHandle f0, int i0, FaceHandle f1, int i1) const
{
  f0->setNeighbor(i0,f1);
  f1->setNeighbor(i1,f0);
}

template <class Vb, class Fb>
inline void
_TriangulationDataStructure2<Vb,Fb>::
deleteFace(FaceHandle f)
{
  faces().erase(f);
}

template <class Vb, class Fb>
inline void
_TriangulationDataStructure2<Vb,Fb>::
deleteVertex(VertexHandle v)
{
  vertices().erase(v);
}

#endif //CGAL_TRIANGULATION_DATA_STRUCTURE_2_H
