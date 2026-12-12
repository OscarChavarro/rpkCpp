// References:
// [SHEW2000] Shewchuk, J. R. "Mesh Generation for Domains with Small Angles".
//     Proc. 16th Annual Symposium on Computational Geometry, ACM, 2000, pp. 1-10.
// [SHEW2002] Shewchuk, J. R. "Delaunay Refinement Algorithms for Triangular
//     Mesh Generation". Computational Geometry 22(1-3), 2002, pp. 21-74.
// [LAWS1977] Lawson, C. L. "Software for C1 Surface Interpolation". JPL
//     Publication 77-30, 1977. Also in Mathematical Software III, Academic
//     Press, 1977, pp. 161-194.
// [GUIB1985] Guibas, L. and Stolfi, J. "Primitives for the Manipulation of
//     General Subdivisions and the Computation of Voronoi Diagrams". ACM
//     Transactions on Graphics 4(2), 1985, pp. 74-123.

#ifndef CONFORMING_TRIANGULATOR_H
#define CONFORMING_TRIANGULATOR_H

#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/_ConstrainedMeshTriangulator.h"

/**
 * Boundary edges are split until every triangle is truly Delaunay. The result is a Delaunay
 * triangulation that has the boundary as the union of some of its edges, so it is not only a
 * constrained one.
 *
 * It is the first of the two rules of the refinement of section [SHEW2000].3, with the clusters of
 * section [SHEW2000].6 for the small angles (see `_TriangulationConformer2`). In that algorithm the
 * edges with a vertex in their diametral circle are split, and when no one is left, "all triangles
 * and edges of the triangulation are Delaunay" (section [SHEW2002].3.1). Here only the ones that do
 * not satisfy the circle criterion of section [LAWS1977].3.1.2, or InCircle test of section
 * [GUIB1985].8, are split. It is also enough, and it needs fewer vertices. That criterion is not in
 * the articles about refinement: it is the one of CGAL. See `_CircleTestCriterion`.
 */
class ConformingTriangulator : public _ConstrainedMeshTriangulator {
protected:
    void buildMesh(const java::ArrayList<_BoundaryEdge>& boundary, const _InteriorConstraints& interior,
        _ConstrainedMesh& mesh) const override;
};

#endif
