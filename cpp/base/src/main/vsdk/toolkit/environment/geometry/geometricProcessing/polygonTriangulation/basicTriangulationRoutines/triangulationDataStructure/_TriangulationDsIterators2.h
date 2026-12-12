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

#ifndef CGAL_TRIANGULATION_DS_ITERATORS_2_H
#define CGAL_TRIANGULATION_DS_ITERATORS_2_H

template <class Tds>
class _TriangulationDsEdgeIterator2
{
public:
  typedef typename Tds::Edge           Edge;
  typedef typename Tds::FaceIterator  FaceIterator;
  typedef typename Tds::FaceHandle    FaceHandle;

  typedef _TriangulationDsEdgeIterator2<Tds>  EdgeIterator;

private:
const Tds* dataStructure;
FaceIterator pos;
mutable Edge edge;

public:
  _TriangulationDsEdgeIterator2(const Tds * tds);
  _TriangulationDsEdgeIterator2(const Tds* tds, int );

  bool  operator==(const EdgeIterator& fi) const ;
  bool  operator!=(const EdgeIterator& fi) const {return !(*this== fi);}
  EdgeIterator&    operator++();
  Edge&     operator*() const ;

private:
  void increment();
  bool associatedEdge();
};

// Edge iterator implementation

template<class Tds>
_TriangulationDsEdgeIterator2<Tds>::
_TriangulationDsEdgeIterator2(const Tds * tds)
 :  dataStructure(tds)
{
  edge.second = 0;
  if (dataStructure->dimension()<= 0) {
    pos = dataStructure->faces().end();       // there is no edge
    return;
  }
  pos = dataStructure->faces().begin();
  if (dataStructure->dimension() == 1) edge.second = 2;
    while ( pos != dataStructure->faces().end() && !associatedEdge())
      increment();
}

template<class Tds>
_TriangulationDsEdgeIterator2<Tds>::
_TriangulationDsEdgeIterator2(const Tds * tds, int )
  : dataStructure(tds)
{
  pos = tds->faces().end();
  edge.second = 0;
  if (dataStructure->dimension() == 1) {edge.second = 2;}
}

template<class Tds>
inline
bool
_TriangulationDsEdgeIterator2<Tds>::
operator==(const EdgeIterator& fi) const
{
  return dataStructure == fi.dataStructure  && pos == fi.pos  && edge.second == fi.edge.second;
}

template<class Tds>
inline
void
_TriangulationDsEdgeIterator2<Tds>::
increment()
{
  if (dataStructure->dimension() == 1) ++pos;
  else  if (edge.second == 2) {edge.second =  0; ++pos;}
  else       edge.second += 1;
  return;
}

template<class Tds>
inline
bool
_TriangulationDsEdgeIterator2<Tds>::
associatedEdge()
{
  if (dataStructure->dimension() == 1) {return true;}
  return FaceHandle(pos) < pos->neighbor(edge.second);
}

template<class Tds>
inline
_TriangulationDsEdgeIterator2<Tds>&
_TriangulationDsEdgeIterator2<Tds>::
operator++()
{
  do     increment();
  while( pos != dataStructure->faces().end() && !associatedEdge());
  return *this;
}

template<class Tds>
inline
typename _TriangulationDsEdgeIterator2<Tds>::Edge&
_TriangulationDsEdgeIterator2<Tds>::
operator*() const
{
  edge.first = pos;
  return edge;
}

#endif //CGAL_TRIANGULATION_DS_ITERATORS_2_H
