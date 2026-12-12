// References:
// [RUPP1995] Ruppert, J. "A Delaunay Refinement Algorithm for Quality
//     2-Dimensional Mesh Generation". Journal of Algorithms 18(3), 1995,
//     pp. 548-585.
// [SHEW2000] Shewchuk, J. R. "Mesh Generation for Domains with Small Angles".
//     Proc. 16th Annual Symposium on Computational Geometry, ACM, 2000, pp. 1-10.
// [SHEW2002] Shewchuk, J. R. "Delaunay Refinement Algorithms for Triangular
//     Mesh Generation". Computational Geometry 22(1-3), 2002, pp. 21-74.

#ifndef GABRIEL_TRIANGULATOR_H
#define GABRIEL_TRIANGULATOR_H

#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/_ConstrainedMeshTriangulator.h"

/**
 * Boundary edges are split until their diametral circles are empty, that is, until no edge is
 * encroached as defined in section [RUPP1995].2. Those edges are in the Gabriel graph of the
 * vertices.
 *
 * It is the first of the two rules of the refinement of section [SHEW2000].3, with the clusters of
 * section [SHEW2000].6 for the small angles, and it is the state of the algorithm of section
 * [SHEW2002].3.1 before splitting its first triangle (figure [SHEW2002].6). All the triangles are
 * Delaunay. See `_TriangulationConformer2` and `_DiametralCircleCriterion`.
 */
class GabrielTriangulator : public _ConstrainedMeshTriangulator {
protected:
    void buildMesh(const java::ArrayList<_BoundaryEdge>& boundary, const _InteriorConstraints& interior,
        _ConstrainedMesh& mesh) const override;
};

#endif
