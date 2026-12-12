// Copyright (c) 2005  INRIA Sophia-Antipolis (France).
// All rights reserved.
//
// This file is part of CGAL (www.cgal.org)
//
// $URL$
// $Id$
// SPDX-License-Identifier: LGPL-3.0-or-later OR LicenseRef-Commercial
//
//
// Author(s)     : Laurent RINEAU

#ifndef CGAL_NO_AFTER_NO_INSERTION_H
#define CGAL_NO_AFTER_NO_INSERTION_H

/** This struct implements an empty afterNoInsertionImpl()
    function. */
struct _NoAfterNoInsertion
{
  template <typename CellHandle, typename Point, typename Zone>
  void afterNoInsertionImpl(const CellHandle&, const Point&,
                            const Zone& )
  {
  }
}; // end _NoAfterNoInsertion

#endif // CGAL_NO_AFTER_NO_INSERTION_H
