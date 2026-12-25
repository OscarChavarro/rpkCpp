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

#include "vsdk/toolkit/common/VSDK.h"

// Iterator that leaves out the positions for which the predicate holds. Its
// values are of the type T.
template <class I, class P, class T>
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

  T& operator*() const { return *position; }
  /// BORROW (return): element at `position`; never deleted by the caller.
  T* operator->() const { return &*position; }

  BOOLEAN operator==(const _FilterIterator& other) const { return position == other.position; }
  BOOLEAN operator!=(const _FilterIterator& other) const { return position != other.position; }

  const I& base() const { return position; }
};

// Sequence that can be traversed from its beginning to its end.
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

  BOOLEAN operator!=(const _HandleIterator& other) const { return position != other.position; }

private:
  I position;
};

#endif // CGAL_FILTER_ITERATOR_H
