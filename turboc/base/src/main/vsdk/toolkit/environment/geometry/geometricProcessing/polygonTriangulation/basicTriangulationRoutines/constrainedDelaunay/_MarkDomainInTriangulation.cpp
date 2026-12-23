// Copyright (c) 2022  GeometryFactory (France).
// All rights reserved.
//
// This file is part of CGAL (www.cgal.org).
//
// $URL$
// $Id$
// SPDX-License-Identifier: GPL-3.0-or-later OR LicenseRef-Commercial
//
// Author(s)     : Andreas Fabri

#include "java/util/ArrayDeque.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/constrainedDelaunay/_MarkDomainInTriangulation.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/triangulationDataStructure/_HandleMap.h"

static void
markDomainInTriangulation(_ConstrainedTriangulation2& /*ct*/,
                          _HandleMap<_DelaunayMeshFaceBase2*, int>& nestingLevel,
                          _ConstrainedTriangulation2::FaceHandle start,
                          int index,
                          ArrayDeque<_ConstrainedTriangulation2::Edge>& border,
                          const _ConstrainedEdgeBorder& borders)
{
  typedef _ConstrainedTriangulation2::FaceHandle FaceHandle;
  typedef _ConstrainedTriangulation2::Edge Edge;

  if(nestingLevel.get(start) != -1){
    return;
  }
  ArrayDeque<FaceHandle> queue;
  queue.addLast(start);

  while(! queue.isEmpty()){
    FaceHandle fh = queue.removeFirst();
    if(nestingLevel.get(fh) == -1){
      nestingLevel.get(fh) = index;
      if(index %2 == 1){
        fh->setInDomain(TRUE);
      }
      for(int i = 0; i < 3; i++){
        Edge e(fh,i);
        FaceHandle n = fh->neighbor(i);
        if(nestingLevel.get(n) == -1){
          if(borders.isBorder(e)) border.addLast(e);
          else queue.addLast(n);
        }
      }
    }
  }
}

void
markDomainInTriangulation(_ConstrainedTriangulation2& cdt, const _ConstrainedEdgeBorder& borders)
{
  typedef _ConstrainedTriangulation2::FaceHandle FaceHandle;
  typedef _ConstrainedTriangulation2::Edge Edge;

  _HandleMap<_DelaunayMeshFaceBase2*, int> nestingLevel(-1);

  _ConstrainedTriangulation2::AllFaceHandles faces = cdt.allFaceHandles();
  _Triangulation2::AllFaceHandleIterator end = faces.end();
  for(_Triangulation2::AllFaceHandleIterator it = faces.begin(); it != end; ++it){
    FaceHandle f = *it;
    f->setInDomain(FALSE);
  }

  ArrayDeque<Edge> border;
  markDomainInTriangulation(cdt, nestingLevel, cdt.infiniteFace(), 0, border, borders);
  while(! border.isEmpty()){
    Edge e = border.removeFirst();
    FaceHandle n = e.first->neighbor(e.second);
    if(nestingLevel.get(n) == -1){
      markDomainInTriangulation(cdt, nestingLevel, n, nestingLevel.get(e.first)+1, border, borders);
    }
  }
}

void
markDomainInTriangulation(_ConstrainedTriangulation2& cdt)
{
  markDomainInTriangulation(cdt, _ConstrainedEdgeBorder(cdt));
}
