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
//                 Menelaos Karavelas <mkaravel@cse.nd.edu>

#ifndef CGAL_TRIANGULATION_DS_CIRCULATORS_2_H
#define CGAL_TRIANGULATION_DS_CIRCULATORS_2_H

template < class Tds>
class _TriangulationDsFaceCirculator2
  : public _TriangulationCwCcw2

{
public:
  typedef _TriangulationDsFaceCirculator2<Tds> FaceCirculator;
  typedef typename Tds::Face                      Face;
  typedef typename Tds::FaceHandle               FaceHandle;
  typedef typename Tds::VertexHandle             VertexHandle;

private:
  VertexHandle center;
  FaceHandle    pos;

public:

  _TriangulationDsFaceCirculator2(VertexHandle v,
                                  FaceHandle f = FaceHandle());

  FaceCirculator& operator++();
  FaceCirculator operator++(int);
  FaceCirculator& operator--();
  FaceCirculator operator--(int);

  bool operator==(const FaceCirculator &fc) const;
  bool operator!=(const FaceCirculator &fc) const;

  bool isEmpty() const;
  bool operator==(decltype(nullptr)) const;

  Face*
  operator->() const
  {
    return &*pos;
  }

  operator FaceHandle()  const {return pos;}
};

template < class Tds >
class _TriangulationDsEdgeCirculator2 :
  public _TriangulationCwCcw2
{
public:
  typedef _TriangulationDsEdgeCirculator2<Tds>  EdgeCirculator;
  typedef typename Tds::Edge                       Edge;
  typedef typename Tds::FaceHandle                FaceHandle;
  typedef typename Tds::VertexHandle              VertexHandle;

private:
  int edgeIndex;
  VertexHandle center;
  FaceHandle  pos;
  mutable Edge edge;

public:
  _TriangulationDsEdgeCirculator2()
    : edgeIndex(0), center(), pos()
  {}

  _TriangulationDsEdgeCirculator2( VertexHandle v,
                                   FaceHandle f = FaceHandle());

  EdgeCirculator& operator++();
  EdgeCirculator operator++(int);

  bool operator==(const EdgeCirculator &vc) const;
  bool operator!=(const EdgeCirculator &vc) const;
  bool operator==(decltype(nullptr)) const;
  bool operator!=(decltype(nullptr)) const;

  Edge*  operator->() const {
    edge.first=pos;
    edge.second= edgeIndex;
    return &edge;
  }

  Edge& operator*() const {
    edge.first=pos;
    edge.second= edgeIndex;
    return edge;
  }
};

template < class Tds >
_TriangulationDsFaceCirculator2<Tds> ::
_TriangulationDsFaceCirculator2(VertexHandle v, FaceHandle f)
  : center(v), pos(f)
{
  if (center == VertexHandle()) pos = FaceHandle();
  else if ( pos == FaceHandle()) pos = v->face();

  if (pos ==  FaceHandle()|| pos->dimension() < 2) {
    center =  VertexHandle() ; pos = FaceHandle(); return;}
}

template < class Tds >
_TriangulationDsFaceCirculator2<Tds>&
_TriangulationDsFaceCirculator2<Tds> ::
operator++()
{
  int i = pos->index(center);
  pos = pos->neighbor(ccw(i));
  return *this;
}

template < class Tds >
_TriangulationDsFaceCirculator2<Tds>
_TriangulationDsFaceCirculator2<Tds> ::
operator++(int)
{
  FaceCirculator tmp(*this);
  ++(*this);
  return tmp;
}

template < class Tds >
_TriangulationDsFaceCirculator2<Tds>&
_TriangulationDsFaceCirculator2<Tds> ::
operator--()
{
   int i = pos->index(center);
   pos = pos->neighbor(cw(i));
   return *this;
}

template < class Tds >
_TriangulationDsFaceCirculator2<Tds>
_TriangulationDsFaceCirculator2<Tds> ::
operator--(int)
{
  FaceCirculator tmp(*this);
  --(*this);
  return tmp;
}

template < class Tds >
inline bool
_TriangulationDsFaceCirculator2<Tds> ::
operator==(const FaceCirculator &fc) const
{
  return (center == fc.center) &&  (pos == fc.pos);
}

template < class Tds >
inline bool
_TriangulationDsFaceCirculator2<Tds> ::
operator!=(const FaceCirculator &fc) const
{
return ! (*this == fc);
}

template < class Tds >
inline bool
_TriangulationDsFaceCirculator2<Tds> ::
isEmpty() const
{
return (center == VertexHandle() ||  pos == FaceHandle() );
}

template < class Tds >
inline bool
_TriangulationDsFaceCirculator2<Tds> ::
operator==(decltype(nullptr)) const
{
  return (center == VertexHandle() ||  pos == FaceHandle() );
}

template < class Tds >
_TriangulationDsEdgeCirculator2<Tds> ::
_TriangulationDsEdgeCirculator2(VertexHandle v, FaceHandle f)
    : center(v), pos(f)
{
  if (center == VertexHandle()) { pos = FaceHandle();}
  else if (pos==FaceHandle()) {pos = v->face();}

  if (pos == FaceHandle() || pos->dimension() < 1){
    edgeIndex = 0; center = VertexHandle(); pos = FaceHandle();return;}
  int i = pos->index(center);
  if (pos->dimension() == 2) {edgeIndex = ccw(i);}
  else {edgeIndex = 2;}
  return;
}

template < class Tds >
_TriangulationDsEdgeCirculator2<Tds>&
_TriangulationDsEdgeCirculator2<Tds> ::
operator++()
{
  int i = pos->index(center);
  if (pos->dimension() == 1) {
    pos = pos->neighbor(i == 0 ? 1 : 0);
    return *this;
  }
  else{
    pos = pos->neighbor(ccw(i));
    i = pos->index(center);
    edgeIndex = ccw(i);
  }
  return *this;
}

template < class Tds >
_TriangulationDsEdgeCirculator2<Tds>
_TriangulationDsEdgeCirculator2<Tds> ::
operator++(int)
{
  EdgeCirculator tmp(*this);
  ++(*this);
  return tmp;
}

template < class Tds >
inline bool
_TriangulationDsEdgeCirculator2<Tds> ::
operator==(const EdgeCirculator &vc) const
{
  return (center == vc.center) &&  (edgeIndex == vc.edgeIndex) && (pos == vc.pos);
}

template < class Tds >
inline bool
_TriangulationDsEdgeCirculator2<Tds> ::
operator!=(const EdgeCirculator &vc) const
{
  return ! (*this == vc);
}

template < class Tds >
inline bool
_TriangulationDsEdgeCirculator2<Tds> ::
operator==(decltype(nullptr)) const
{
  return (center == VertexHandle() || pos == FaceHandle());
}

template < class Tds >
inline bool
_TriangulationDsEdgeCirculator2<Tds> ::
operator!=(decltype(nullptr)) const
{
  return !(*this == nullptr);
}

#endif //CGAL_TRIANGULATION_DS_CIRCULATORS_2_H
