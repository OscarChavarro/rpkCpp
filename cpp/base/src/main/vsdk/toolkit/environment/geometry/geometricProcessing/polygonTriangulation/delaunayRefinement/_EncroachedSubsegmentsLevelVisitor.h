// Copyright (c) 2004-2006  INRIA Sophia-Antipolis (France).
// All rights reserved.
//
// This file is part of CGAL (www.cgal.org).
//
// $URL$
// $Id$
// SPDX-License-Identifier: GPL-3.0-or-later OR LicenseRef-Commercial
//
//
// Author(s)     : Laurent RINEAU

// References:
// [RINE2007] Rineau, L. and Yvinec, M. "A generic software design for Delaunay
//     refinement meshing". Computational Geometry 38(1-2), 2007, pp. 100-110.
// [SHEW2002] Shewchuk, J. R. "Delaunay Refinement Algorithms for Triangular
//     Mesh Generation". Computational Geometry 22(1-3), 2002, pp. 21-74.

#ifndef CGAL_ENCROACHED_SUBSEGMENTS_LEVEL_VISITOR_H
#define CGAL_ENCROACHED_SUBSEGMENTS_LEVEL_VISITOR_H

/**
 * Visitor of `_EncroachedSubsegmentsLevelBase` when it is called from `_BadTrianglesLevel`.
 *
 * As described in section [RINE2007].3.2, when a level inserts a point, the sets of elements to be
 * refined of the other levels have to be updated, and the visitors do it. It is Visitor_for_edges
 * from figure [RINE2007].1: it updates the set of bad faces after the division of an edge. It is
 * also part of the subroutine NewVertex, lines 54 and 55 of figure [SHEW2002].39.
 *
 * It also keeps the marks of the faces in the domain at each side of the edge, that the articles do
 * not have: they remove the triangles that are outside of the domain.
 *
 * \param FacesMesher should be instantiated with `_BadTrianglesLevelBase`.
 */
template <typename FacesMesher>
class _EncroachedSubsegmentsLevelVisitor : public _NullMeshVisitor
{
public:
  typedef typename FacesMesher::Triangulation Tr;
  typedef typename Tr::Edge Edge;
  typedef typename Tr::VertexHandle VertexHandle;
  typedef typename Tr::FaceHandle FaceHandle;
  typedef typename Tr::Point Point;
  typedef typename _TriangulationMesherLevelTraits2<Tr>::Zone Zone;

  typedef typename FacesMesher::PreviousLevel EdgesMesher;
private:
  typename Zone::Faces zoneFaces;
  FacesMesher& facesMesher;
  EdgesMesher& edgesMesher;
  _NullMeshVisitor& nullMeshVisitor;

public:
  _EncroachedSubsegmentsLevelVisitor(FacesMesher& facesMesher,
                                     EdgesMesher& edgesMesher,
                                     _NullMeshVisitor& null)
    : facesMesher(facesMesher),
      edgesMesher(edgesMesher),
      nullMeshVisitor(null)
  {
  }

  _NullMeshVisitor previousLevel() const { return nullMeshVisitor; }

  /**
   * Stores the vertices of the edge `e`, and whether the faces at its left and at its right are in
   * the domain.
   */
  void beforeConflicts(const Edge& e, const Point&)
  {
    const FaceHandle& fh = e.first;
    const int edgeIndex = e.second;

    typename EdgesMesher::SplitSubsegment subsegment;
    subsegment.startVertex = fh->vertex(Tr::cw (edgeIndex));
    subsegment.endVertex = fh->vertex(Tr::ccw(edgeIndex));
    subsegment.isRightInDomain = fh->isInDomain();
    subsegment.isLeftInDomain = fh->neighbor(edgeIndex)->isInDomain();
    edgesMesher.setSplitSubsegment(subsegment);
  }

  void beforeInsertion(const Edge&, const Point& p, Zone& z)
  {
    facesMesher.beforeInsertionImpl(FaceHandle(), p, z);
    if(z.locateType == Tr::VERTEX) {
      zoneFaces = z.faces;
    } else {
      zoneFaces.clear();
    }
  }

  /** Restore markers in the star of `v`, and adds its bad faces to the set of their level. */
  void afterInsertion(const VertexHandle& v)
  {
    Tr& tr = facesMesher.triangulationRefImpl();
    const typename EdgesMesher::SplitSubsegment& subsegment = edgesMesher.getSplitSubsegment();

    int dummy;
    // if we put edgeIndex instead of dummy, Intel C++ does not find
    // a matching function for isEdge
    FaceHandle fh;

    tr.isEdge(subsegment.startVertex, v, fh, dummy);
    // set fh to the face at the right of [va,v]

    typename Tr::FaceCirculator fc = tr.incidentFaces(v, fh), fcbegin(fc);
    // circulators are counterclockwise, so we start at the right of
    // [va,v]
    do {
      if( !tr.isInfinite(fc) )
        fc->setInDomain(subsegment.isRightInDomain);
      ++fc;
    } while ( fc->vertex(tr.ccw(fc->index(v))) != subsegment.endVertex );
    // we are now at the left of [va,vb]
    do {
      if( !tr.isInfinite(fc) )
        fc->setInDomain(subsegment.isLeftInDomain);
      ++fc;
    } while ( fc != fcbegin );

    // then let's update bad faces
    if(zoneFaces.isEmpty()) facesMesher.computeNewBadTriangles(v);
    else facesMesher.computeNewBadTriangles(zoneFaces);
  }

  template <typename E, typename P, typename Z>
  void afterNoInsertion(E, P, Z) const {}
}; // end class _EncroachedSubsegmentsLevelVisitor

/**
 * This class is the visitor for _BadTrianglesLevel<Tr>. It only links the one of the edges, with
 * `previousLevel` (section [RINE2007].3.2): the insertion of a circumcenter does not encroach upon
 * any edge, because it has been tested before.
 */
template <typename FacesMesher>
class _BadTrianglesLevelVisitor
{
public:
  typedef _EncroachedSubsegmentsLevelVisitor<FacesMesher> PreviousLevel;
  typedef typename FacesMesher::PreviousLevel EdgesMesher;

private:
  PreviousLevel previous;

public:

  _BadTrianglesLevelVisitor(FacesMesher& facesMesher,
                            EdgesMesher& edgesMesher,
                            _NullMeshVisitor& null)
    : previous(facesMesher, edgesMesher, null)
  {
  }

  PreviousLevel& previousLevel() { return previous; }

  template <typename E, typename P>
  void beforeConflicts(E, P) const {}

  template <typename E, typename P, typename Z>
  void beforeInsertion(E, P, Z) const {}

  template <typename V>
  void afterInsertion(V) const {}

  template <typename E, typename P, typename Z>
  void afterNoInsertion(E, P, Z) const {}
}; // end class _BadTrianglesLevelVisitor

#endif // CGAL_ENCROACHED_SUBSEGMENTS_LEVEL_VISITOR_H
