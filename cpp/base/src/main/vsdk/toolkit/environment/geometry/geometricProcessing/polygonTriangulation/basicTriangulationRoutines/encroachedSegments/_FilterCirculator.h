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

template <class Circ, class Pred>
class _FilterCirculator : public Circ
{
  bool isNull;
  Pred test;

public:
  typedef _FilterCirculator<Circ,Pred> Self;

  _FilterCirculator(const Self& c): Circ(c), isNull(c.isNull),
    test(c.test) {}

  Self& operator=(const Self& c)
    {
      static_cast<Circ&>(*this) = static_cast<const Circ&>(c);
      isNull=c.isNull;
      test=c.test;
      return *this;
    }

  _FilterCirculator(const Circ& c, const Pred& p=Pred())
    : test(p)
    {
      Circ circ(c);
      if(test(circ))
        isNull=false;
      else
        {
          Circ end(c);
          do {
            ++circ;
          } while( !test(circ) && end != circ );
          isNull = (end == circ);
        }
      static_cast<Circ&>(*this) = circ;
    }

  bool operator==( decltype(nullptr) ) const {
    return isNull;
  }

  bool operator==(const Self& c) const
    {
      return isNull==c.isNull && this->Circ::operator==(c);
    }

  bool operator!=( const Self& c) const { return !(*this == c); }

  Self& operator++() {
    do {
      this->Circ::operator++();
    } while( !test(static_cast<Circ&>(*this)) );
    return *this;
  }
};

#endif
