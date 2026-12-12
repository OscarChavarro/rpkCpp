// Copyright (c) 2003
// Utrecht University (The Netherlands),
// ETH Zurich (Switzerland),
// INRIA Sophia-Antipolis (France),
// Max-Planck-Institute Saarbruecken (Germany),
// and Tel-Aviv University (Israel).  All rights reserved.
//
// This file is part of CGAL (www.cgal.org)
//
// $URL$
// $Id$
// SPDX-License-Identifier: LGPL-3.0-or-later OR LicenseRef-Commercial
//
//
// Author(s)     : Michael Hoffmann <hoffmann@inf.ethz.ch>
//                 Lutz Kettner <kettner@mpi-sb.mpg.de>
//                 Sylvain Pion

#ifndef CGAL_FILTER_ITERATOR_H
#define CGAL_FILTER_ITERATOR_H

// Iterator that leaves out the positions for which the predicate holds.
template <class I, class P>
class _FilterIterator
{
  I pastTheEnd;
  I position;
  P isAccepted;

public:
  _FilterIterator(I end, const P& predicate)
    : pastTheEnd(end), position(end), isAccepted(predicate) {}

  _FilterIterator(I end, const P& predicate, I start)
    : pastTheEnd(end), position(start), isAccepted(predicate)
  {
    while(position != pastTheEnd && isAccepted(position))
      ++position;
  }

  _FilterIterator& operator++()
  {
    do { ++position; } while(position != pastTheEnd && isAccepted(position));
    return *this;
  }

  _FilterIterator operator++(int)
  {
    _FilterIterator previous(*this);
    ++(*this);
    return previous;
  }

  auto operator*() const -> decltype(*position) { return *position; }
  auto operator->() const -> decltype(&*position) { return &*position; }

  bool operator==(const _FilterIterator& other) const { return position == other.position; }
  bool operator!=(const _FilterIterator& other) const { return position != other.position; }

  const I& base() const { return position; }
};

// Sequence that can be traversed with a range-based for.
template <class I>
class _IteratorRange
{
public:
  _IteratorRange(I begin, I end) : first(begin), pastTheEnd(end) {}

  I begin() const { return first; }
  I end() const { return pastTheEnd; }

private:
  I first;
  I pastTheEnd;
};

// Iterator whose values are the handles of the elements of another iterator.
template <class I, class Handle>
class _HandleIterator
{
public:
  explicit _HandleIterator(const I& iterator) : position(iterator) {}

  _HandleIterator& operator++()
  {
    ++position;
    return *this;
  }

  Handle operator*() const { return position; }

  bool operator!=(const _HandleIterator& other) const { return position != other.position; }

private:
  I position;
};

template <class Handle, class I>
_IteratorRange<_HandleIterator<I, Handle> > handleRange(const I& begin, const I& end)
{
  typedef _HandleIterator<I, Handle> Iterator;
  return _IteratorRange<Iterator>(Iterator(begin), Iterator(end));
}

#endif // CGAL_FILTER_ITERATOR_H
