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
// Author(s)     : Mariette Yvinec <Mariette.Yvinec@sophia.inria.fr>
//                 Sylvain Pion
//                 Andreas Fabri   <Andreas.Fabri@geometryfactory.com>

#ifndef CGAL_TRIANGULATION_UTILS_2_H
#define CGAL_TRIANGULATION_UTILS_2_H

template < class T = void >
struct _TriangulationCwCcwStatic2 {
static const int ccwMap[3];
static const int cwMap[3];
};
template < class T >
const int _TriangulationCwCcwStatic2<T>::ccwMap[3] = {1, 2, 0};

template < class T >
const int _TriangulationCwCcwStatic2<T>::cwMap[3] = {2, 0, 1};

class _TriangulationCwCcw2
  : public  _TriangulationCwCcwStatic2<>
{
public:
  static int ccw(const int i)
    {
      return ccwMap[i];
    }

  static int cw(const int i)
    {
      return cwMap[i];
    }
};

#endif //CGAL_TRIANGULATION_UTILS_2_H
