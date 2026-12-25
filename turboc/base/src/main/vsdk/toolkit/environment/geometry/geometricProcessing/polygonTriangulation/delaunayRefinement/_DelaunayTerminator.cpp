// Copyright (c) 2004-2006  INRIA Sophia-Antipolis (France).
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
// References:
// [RUPP1995] Ruppert, J. "A Delaunay Refinement Algorithm for Quality
//     2-Dimensional Mesh Generation". Journal of Algorithms 18(3), 1995,
//     pp. 548-585.
// [SHEW2000] Shewchuk, J. R. "Mesh Generation for Domains with Small Angles".
//     Proc. 16th Annual Symposium on Computational Geometry, ACM, 2000, pp. 1-10.
// [SHEW2002] Shewchuk, J. R. "Delaunay Refinement Algorithms for Triangular
//     Mesh Generation". Computational Geometry 22(1-3), 2002, pp. 21-74.
// [RINE2007] Rineau, L. and Yvinec, M. "A generic software design for Delaunay
//     refinement meshing". Computational Geometry 38(1-2), 2007, pp. 100-110.

#include "java/util/ArrayDeque.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/delaunayRefinement/_DelaunayTerminator.h"

_DelaunayTerminator::
_DelaunayTerminator(_ConstrainedMesh& tr, const _DelaunayMeshSizeCriteria2& initialCriteria)
  : triangulation(tr),
    criteria(initialCriteria),
    nullLevel(),
    nullVisitor(),
    clusters(tr),
    subsegmentsLevel(tr, clusters, encroachmentCriterion, nullLevel),
    trianglesLevel(tr, criteria, subsegmentsLevel),
    visitor(trianglesLevel, subsegmentsLevel, nullVisitor)
{
}

void
_DelaunayTerminator::
markFacets(_ConstrainedMesh& tr,
           const Seeds& seeds,
           BOOLEAN mark)
{
  if (tr.dimension()<2) return;
  if( !seeds.isEmpty() )
    {
      for(_Triangulation2::AllFacesIterator it=tr.allFacesBegin();
          it!=tr.allFacesEnd();
          ++it)
        it->setInDomain(!mark);

      for(long i = 0; i < seeds.size(); ++i)
        {
          /// ARENA: face of the `_CompactContainer` of the triangulation; valid until it is erased.
          FaceHandle fhRef=tr.locate(seeds.get(i));
          if(fhRef != NULL)
            propagateMarks(fhRef, mark);
        }
      propagateMarks(tr.infiniteFace(), FALSE);
    }
  else
    markConvexHull(tr);
}

void
_DelaunayTerminator::
markConvexHull(_ConstrainedMesh& tr)
{
  for(_Triangulation2::AllFacesIterator fit=tr.allFacesBegin();
      fit!=tr.allFacesEnd();
      ++fit)
    fit->setInDomain(TRUE);
  propagateMarks(tr.infiniteFace(), FALSE);
}

void
_DelaunayTerminator::
propagateMarks(const FaceHandle fhRef, BOOLEAN mark)
{
  ArrayDeque<_DelaunayMeshFaceBase2*> faceQueue;
  fhRef->setInDomain(mark);
  faceQueue.addLast(fhRef);
  while( !faceQueue.isEmpty() )
    {
      /// ARENA: face of the `_CompactContainer` of the triangulation; valid until it is erased.
      FaceHandle currentRef = faceQueue.removeFirst();
      for(int i=0;i<3;i++)
        {
          /// ARENA: face of the `_CompactContainer` of the triangulation; valid until it is erased.
          const FaceHandle nbRef = currentRef->neighbor(i);
          if( !currentRef->isConstrained(i) && (mark != nbRef->isInDomain()) )
            {
              nbRef->setInDomain(mark);
              faceQueue.addLast(nbRef);
            }
        }
    }
}

void
_DelaunayTerminator::
init()
{
  propagateMarks(triangulation.infiniteFace(), FALSE);
  clusters.createClusters();
  subsegmentsLevel.scanTriangulation();
  trianglesLevel.scanTriangulation();
}

void
_DelaunayTerminator::
refineMesh()
{
  trianglesLevel.refine(visitor);
}

void
refineDelaunayMesh(_ConstrainedMesh& t, const _DelaunayMeshSizeCriteria2& criteria)
{
  _DelaunayTerminator mesher(t, criteria);
  mesher.init();
  mesher.refineMesh();
}
