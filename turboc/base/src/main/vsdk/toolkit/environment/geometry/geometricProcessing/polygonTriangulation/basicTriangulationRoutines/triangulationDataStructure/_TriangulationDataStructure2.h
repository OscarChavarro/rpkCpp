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

#ifndef CGAL_TRNG_DATA_STRUCTURE_2_H
#define CGAL_TRNG_DATA_STRUCTURE_2_H

#include <stddef.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/triangulationDataStructure/_CompactContainer.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/triangulationDataStructure/_FilterIterator.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/triangulationDataStructure/_HandlePair.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/constrainedDelaunay/_DelaunayMeshFaceBase2.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/constrainedDelaunay/_DelaunayMeshVertexBase2.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/triangulationDataStructure/_TriangulationDsIterators2.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/triangulationDataStructure/_TriangulationDsCirculators2.h"

/**
 * Combinatorial part of the triangulations: the triangulation data structure of section
 * [BOIS2002].4.1, that is the container of the faces and the vertices, and has all the operations
 * that do not depend on the positions. It is the middle layer of section [BOIS2002].4.2 (figure
 * [BOIS2002].3): its faces and vertices derive from the base classes of the bottom one.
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
class _TriangulationDataStructure2
  :public _TriangulationCwCcw2
{
  typedef _TriangulationDataStructure2  Tds;

public:

  typedef _DelaunayMeshVertexBase2                  Vertex;
  typedef _DelaunayMeshFaceBase2                    Face;

  typedef _CompactContainer<_DelaunayMeshFaceBase2>    FaceRange;
  typedef _CompactContainer<_DelaunayMeshVertexBase2>  VertexRange;

  typedef _CompactContainerIterator<_DelaunayMeshFaceBase2>    FaceIterator;
  typedef _CompactContainerIterator<_DelaunayMeshVertexBase2>  VertexIterator;
  typedef _TriangulationDsEdgeIterator2             EdgeIterator;

  typedef _TriangulationDsFaceCirculator2    FaceCirculator;
  typedef _TriangulationDsEdgeCirculator2    EdgeCirculator;

  typedef _DelaunayMeshVertexBase2*                 VertexHandle;
  typedef _DelaunayMeshFaceBase2*                   FaceHandle;
  typedef _HandlePair<_DelaunayMeshFaceBase2*, int> Edge;

  typedef _HandleIterator<_CompactContainerIterator<_DelaunayMeshFaceBase2>,
                          _DelaunayMeshFaceBase2*>  FaceHandleIterator;
  typedef _IteratorRange<_HandleIterator<
    _CompactContainerIterator<_DelaunayMeshFaceBase2>,
    _DelaunayMeshFaceBase2*> >                      FaceHandles;

protected:
  int currentDimension;
  FaceRange   faceContainer;
  VertexRange vertexContainer;

  //CREATORS - DESTRUCTORS
public:
  _TriangulationDataStructure2();

  ~_TriangulationDataStructure2();

  //ACCESS FUNCTIONS
  // We need the casts because TDS is not const-correct.
  FaceRange& faces()             { return faceContainer;}
  FaceRange& faces() const
    { return  ((Tds*)this)->faceContainer;}
  VertexRange& vertices()         {return vertexContainer;}
  VertexRange& vertices() const
    {return  ((Tds*)this)->vertexContainer;}

  int  dimension() const { return currentDimension;  }
  long numberOfVertices() const {return vertices().size();}

  /// ARENA: `vaRef`, `vbRef`: vertex of the `_CompactContainer` of the triangulation; valid until
  /// it is erased.
  /// ARENA: `frRef`: face of the `_CompactContainer` of the triangulation; valid until it is
  /// erased.
  BOOLEAN isEdge(VertexHandle vaRef, VertexHandle vbRef,
              FaceHandle& frRef,  int& i) const;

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
    return FaceHandles(FaceHandleIterator(facesBegin()), FaceHandleIterator(facesEnd()));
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

  /// ARENA: `vRef`: vertex of the `_CompactContainer` of the triangulation; valid until it is
  /// erased.
  /// ARENA: `fRef`: face of the `_CompactContainer` of the triangulation; valid until it is erased.
  FaceCirculator incidentFaces(VertexHandle vRef,
                               FaceHandle fRef = NULL) const{
    return FaceCirculator(vRef,fRef);
  }

  /// ARENA: `vRef`: vertex of the `_CompactContainer` of the triangulation; valid until it is
  /// erased.
  /// ARENA: `fRef`: face of the `_CompactContainer` of the triangulation; valid until it is erased.
  EdgeCirculator incidentEdges(VertexHandle vRef,
                               FaceHandle fRef = NULL) const{
    return EdgeCirculator(vRef,fRef);
  }

  /// ARENA: `fRef`: face of the `_CompactContainer` of the triangulation; valid until it is erased.
  /// BORROW (return): result of `_TriangulationDsFaceBase2::vertex`; never deleted by the caller.
  VertexHandle
  mirrorVertex(FaceHandle fRef, int i) const
  {
  return fRef->neighbor(i)->vertex(mirrorIndex(fRef,i));
  }

  /// ARENA: `fRef`: face of the `_CompactContainer` of the triangulation; valid until it is erased.
  int
  mirrorIndex(FaceHandle fRef, int i) const
  {
    // return the index of opposite vertex in neighbor(i);
    if (fRef->dimension() == 1) {
      const int j = fRef->neighbor(i)->index(fRef->vertex((i==0) ? 1 : 0));
      return (j==0) ? 1 : 0;
    }
    return ccw( fRef->neighbor(i)->index(fRef->vertex(ccw(i))));
  }

  Edge
  mirrorEdge(const Edge e) const
  {
    return Edge(e.getFirst()->neighbor(e.getSecond()),
                mirrorIndex(e.getFirst(),  e.getSecond()));
  }

  // MODIFY
  /// ARENA: `fRef`: face of the `_CompactContainer` of the triangulation; valid until it is erased.
  void flip(FaceHandle fRef, int i);

  /// ARENA (return): vertex of the `_CompactContainer` of the triangulation; valid until it is
  /// erased.
  VertexHandle insertFirst();
  /// ARENA (return): vertex of the `_CompactContainer` of the triangulation; valid until it is
  /// erased.
  VertexHandle insertSecond();
  /// ARENA: `fRef`: face of the `_CompactContainer` of the triangulation; valid until it is erased.
  /// ARENA (return): vertex of the `_CompactContainer` of the triangulation; valid until it is
  /// erased.
  VertexHandle insertInFace(FaceHandle fRef);
  /// ARENA: `fRef`: face of the `_CompactContainer` of the triangulation; valid until it is erased.
  /// ARENA (return): vertex of the `_CompactContainer` of the triangulation; valid until it is
  /// erased.
  VertexHandle insertInEdge(FaceHandle fRef, int i);
  /// ARENA: `wRef`: vertex of the `_CompactContainer` of the triangulation; valid until it is
  /// erased.
  /// ARENA (return): vertex of the `_CompactContainer` of the triangulation; valid until it is
  /// erased.
  VertexHandle insertDimUp(VertexHandle wRef = NULL,
                           BOOLEAN orient=TRUE);

  /// ARENA: `vRef`: vertex of the `_CompactContainer` of the triangulation; valid until it is
  /// erased.
  void remove1D(VertexHandle vRef);

  /// ARENA: `vRef`: vertex of the `_CompactContainer` of the triangulation; valid until it is
  /// erased.
  void removeSecond(VertexHandle vRef);
  /// ARENA: `vRef`: vertex of the `_CompactContainer` of the triangulation; valid until it is
  /// erased.
  void removeDimDown(VertexHandle vRef);

  /// ARENA (return): vertex of the `_CompactContainer` of the triangulation; valid until it is
  /// erased.
  VertexHandle createVertex();
  /// ARENA (return): face of the `_CompactContainer` of the triangulation; valid until it is
  /// erased.
  FaceHandle createFace();

 /// ARENA: `f1Ref`, `f2Ref`, `f3Ref`: face of the `_CompactContainer` of the triangulation; valid
 /// until it is erased.
 /// ARENA (return): face of the `_CompactContainer` of the triangulation; valid until it is erased.
 FaceHandle createFace(FaceHandle f1Ref, int i1,
                       FaceHandle f2Ref, int i2,
                       FaceHandle f3Ref, int i3);
  /// ARENA: `f1Ref`, `f2Ref`: face of the `_CompactContainer` of the triangulation; valid until it
  /// is erased.
  /// ARENA (return): face of the `_CompactContainer` of the triangulation; valid until it is
  /// erased.
  FaceHandle createFace(FaceHandle f1Ref, int i1,
                        FaceHandle f2Ref, int i2);
  /// ARENA: `f1Ref`: face of the `_CompactContainer` of the triangulation; valid until it is
  /// erased.
  /// ARENA: `vRef`: vertex of the `_CompactContainer` of the triangulation; valid until it is
  /// erased.
  /// ARENA (return): face of the `_CompactContainer` of the triangulation; valid until it is
  /// erased.
  FaceHandle createFace(FaceHandle f1Ref, int i1, VertexHandle vRef);
  /// ARENA: `v1Ref`, `v2Ref`, `v3Ref`: vertex of the `_CompactContainer` of the triangulation;
  /// valid until it is erased.
  /// ARENA (return): face of the `_CompactContainer` of the triangulation; valid until it is
  /// erased.
  FaceHandle createFace(VertexHandle v1Ref,
                        VertexHandle v2Ref,
                        VertexHandle v3Ref);
  /// ARENA: `v1Ref`, `v2Ref`, `v3Ref`: vertex of the `_CompactContainer` of the triangulation;
  /// valid until it is erased.
  /// ARENA: `f1Ref`, `f2Ref`, `f3Ref`: face of the `_CompactContainer` of the triangulation; valid
  /// until it is erased.
  /// ARENA (return): face of the `_CompactContainer` of the triangulation; valid until it is
  /// erased.
  FaceHandle createFace(VertexHandle v1Ref,
                        VertexHandle v2Ref,
                        VertexHandle v3Ref,
                        FaceHandle f1Ref,
                        FaceHandle f2Ref,
                        FaceHandle f3Ref);

  /// ARENA: `f0Ref`, `f1Ref`: face of the `_CompactContainer` of the triangulation; valid until it
  /// is erased.
  void setAdjacency(FaceHandle f0Ref, int i0, FaceHandle f1Ref, int i1) const;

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
  /// ARENA (return): vertex of the `_CompactContainer` of the triangulation; valid until it is
  /// erased.
  VertexHandle starHole(const ArrayList<Edge>& boundary,
                        const ArrayList<FaceHandle>& reusable);

private:
  /// ARENA: `fnRef`: face of the `_CompactContainer` of the triangulation; valid until it is
  /// erased.
  /// ARENA: `vRef`: vertex of the `_CompactContainer` of the triangulation; valid until it is
  /// erased.
  /// ARENA (return): face of the `_CompactContainer` of the triangulation; valid until it is
  /// erased.
  FaceHandle  resetOrCreateFace(FaceHandle fnRef,
                                int in,
                                VertexHandle vRef,
                                const ArrayList<FaceHandle>& reusable,
                                long& reused);
};

#endif //CGAL_TRNG_DATA_STRUCTURE_2_H
