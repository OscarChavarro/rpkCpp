// Copyright (c) 2003  INRIA Sophia-Antipolis (France).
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

#ifndef CGAL_TRIANGULATION_DUMMY_TDS_2_H
#define CGAL_TRIANGULATION_DUMMY_TDS_2_H

// Dummy TDS which provides all types that a vertex_base or cell_base can use.
struct _DummyTds2 {
  struct VertexHandle {};
  struct FaceHandle {};
};

#endif // CGAL_TRIANGULATION_DUMMY_TDS_2_H
