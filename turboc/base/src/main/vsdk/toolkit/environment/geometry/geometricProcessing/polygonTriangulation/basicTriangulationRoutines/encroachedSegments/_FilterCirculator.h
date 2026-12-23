// Copyright (c) 2003-2004  INRIA Sophia-Antipolis (France).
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

#ifndef CGAL_FILTRED_CIRCULATOR_H
#define CGAL_FILTRED_CIRCULATOR_H

#include "vsdk/toolkit/common/VSDK.h"

template <class Circ, class Pred>
class _FilterCirculator : public Circ
{
  BOOLEAN isNull;
  Pred test;

public:
  _FilterCirculator(const _FilterCirculator& c): Circ(c), isNull(c.isNull),
    test(c.test) {}

  _FilterCirculator& operator=(const _FilterCirculator& c)
    {
      ((Circ&)*this) = (const Circ&)c;
      isNull=c.isNull;
      test=c.test;
      return *this;
    }

  _FilterCirculator(const Circ& c, const Pred& p)
    : test(p)
    {
      Circ circ(c);
      if(test(circ))
        isNull=FALSE;
      else
        {
          Circ end(c);
          do {
            ++circ;
          } while( !test(circ) && end != circ );
          isNull = (end == circ);
        }
      ((Circ&)*this) = circ;
    }

  // C++ port note: in cpp it is the comparison with a null pointer.
  BOOLEAN isEmpty() const {
    return isNull;
  }

  BOOLEAN operator==(const _FilterCirculator& c) const
    {
      return isNull==c.isNull && Circ::operator==(c);
    }

  BOOLEAN operator!=( const _FilterCirculator& c) const { return !(*this == c); }

  _FilterCirculator& operator++() {
    do {
      Circ::operator++();
    } while( !test((Circ&)*this) );
    return *this;
  }
};

#endif
