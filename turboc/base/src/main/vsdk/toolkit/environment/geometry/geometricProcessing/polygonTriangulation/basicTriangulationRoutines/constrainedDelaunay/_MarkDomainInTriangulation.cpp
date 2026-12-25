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

/// ARENA: `startRef`: face of the `_CompactContainer` of the triangulation; valid until it is
/// erased.
static void
markDomainInTriangulation(_ConstrainedTriangulation2& /*ct*/,
                          _HandleMap<_DelaunayMeshFaceBase2*, int>& nestingLevel,
                          _ConstrainedTriangulation2::FaceHandle startRef,
                          int index,
                          ArrayDeque<_ConstrainedTriangulation2::Edge>& border,
                          const _ConstrainedEdgeBorder& borders)
{
  typedef _ConstrainedTriangulation2::FaceHandle FaceHandle;
  typedef _ConstrainedTriangulation2::Edge Edge;

  if(nestingLevel.get(startRef) != -1){
    return;
  }
  ArrayDeque<FaceHandle> queue;
  queue.addLast(startRef);

  while(! queue.isEmpty()){
    /// ARENA: face of the `_CompactContainer` of the triangulation; valid until it is erased.
    FaceHandle fhRef = queue.removeFirst();
    if(nestingLevel.get(fhRef) == -1){
      nestingLevel.get(fhRef) = index;
      if(index %2 == 1){
        fhRef->setInDomain(TRUE);
      }
      for(int i = 0; i < 3; i++){
        Edge e(fhRef,i);
        /// ARENA: face of the `_CompactContainer` of the triangulation; valid until it is erased.
        FaceHandle nRef = fhRef->neighbor(i);
        if(nestingLevel.get(nRef) == -1){
          if(borders.isBorder(e)) border.addLast(e);
          else queue.addLast(nRef);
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
    /// ARENA: face of the `_CompactContainer` of the triangulation; valid until it is erased.
    FaceHandle fRef = *it;
    fRef->setInDomain(FALSE);
  }

  ArrayDeque<Edge> border;
  markDomainInTriangulation(cdt, nestingLevel, cdt.infiniteFace(), 0, border, borders);
  while(! border.isEmpty()){
    Edge e = border.removeFirst();
    /// ARENA: face of the `_CompactContainer` of the triangulation; valid until it is erased.
    FaceHandle nRef = e.getFirst()->neighbor(e.getSecond());
    if(nestingLevel.get(nRef) == -1){
      markDomainInTriangulation(cdt, nestingLevel, nRef, nestingLevel.get(e.getFirst())+1, border, borders);
    }
  }
}

void
markDomainInTriangulation(_ConstrainedTriangulation2& cdt)
{
  markDomainInTriangulation(cdt, _ConstrainedEdgeBorder(cdt));
}
