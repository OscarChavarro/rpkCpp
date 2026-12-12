// References:
// [RUPP1995] Ruppert, J. "A Delaunay Refinement Algorithm for Quality
//     2-Dimensional Mesh Generation". Journal of Algorithms 18(3), 1995,
//     pp. 548-585.
// [SHEW2000] Shewchuk, J. R. "Mesh Generation for Domains with Small Angles".
//     Proc. 16th Annual Symposium on Computational Geometry, ACM, 2000, pp. 1-10.
// [SHEW2002] Shewchuk, J. R. "Delaunay Refinement Algorithms for Triangular
//     Mesh Generation". Computational Geometry 22(1-3), 2002, pp. 21-74.

#ifndef REFINED_TRIANGULATOR_H
#define REFINED_TRIANGULATOR_H

#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/_ConstrainedMeshTriangulator.h"

/**
 * Delaunay refinement: bounded angles and bounded edge length. Vertices are added in the boundary
 * and in the interior of the polygon.
 *
 * It is the algorithm of section [RUPP1995].2, with the handling of the small angles of section
 * [SHEW2000].6. See `_DelaunayTerminator`, which has the correspondence with the pseudo-code of
 * appendix [SHEW2002].A, and `_DelaunayMeshSizeCriteria2`. The boundary is previously divided in
 * pieces of the desired length, which is not in the articles.
 *
 * When the polygon has small angles, some triangles near them may have angles that are smaller than
 * the bound. Section [SHEW2000].2 proves that it is not always possible to avoid them.
 */
class RefinedTriangulator : public _ConstrainedMeshTriangulator {
public:
    static constexpr int DEFAULT_TRIANGLE_COUNT = 150;

    // When the desired edge length is zero, it is derived from the area of the polygon
    // and the approximate number of triangles.
    explicit RefinedTriangulator(double edgeLength = 0.0, int targetTriangleCount = DEFAULT_TRIANGLE_COUNT);

protected:
    void buildMesh(const java::ArrayList<_BoundaryEdge>& boundary, const _InteriorConstraints& interior,
        _ConstrainedMesh& mesh) const override;

private:
    // Squared sine of the smallest angle (20.7 degrees). It is the largest bound for which the
    // refinement is proven to finish: B = sqrt(2) in theorem 2 of section [SHEW2000].4.
    static constexpr double MINIMUM_ANGLE_BOUND = 0.125;

    // Longest edge accepted in a triangle, relative to the desired edge length.
    static constexpr double EDGE_LENGTH_TOLERANCE = 1.4;

    const double edgeLength;
    const int targetTriangleCount;

    double chooseEdgeLength(const java::ArrayList<_BoundaryEdge>& boundary) const;
};

#endif
