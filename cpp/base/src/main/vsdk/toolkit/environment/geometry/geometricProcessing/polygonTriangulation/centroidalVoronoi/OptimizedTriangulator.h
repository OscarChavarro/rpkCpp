// References:
// [LLOY1982] Lloyd, S. P. "Least Squares Quantization in PCM". IEEE
//     Transactions on Information Theory 28(2), 1982, pp. 129-137.
// [DU1999] Du, Q., Faber, V. and Gunzburger, M. "Centroidal Voronoi
//     Tessellations: Applications and Algorithms". SIAM Review 41(4), 1999,
//     pp. 637-676.
// [TOUR2010b] Tournois, J., Alliez, P. and Devillers, O. "2D Centroidal Voronoi
//     Tessellations with Constraints". Numerical Mathematics: Theory, Methods
//     and Applications 3(2), 2010, pp. 212-222.

#ifndef OPTIMIZED_TRIANGULATOR_H
#define OPTIMIZED_TRIANGULATOR_H

#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/delaunayRefinement/RefinedTriangulator.h"

/**
 * Delaunay refinement followed by Lloyd smoothing of interior vertices. The second stage is the
 * "Method I" of section [LLOY1982].VI, as described for any dimension in section [DU1999].5.2. It
 * is applied to a triangulation with constraints with the bounded Voronoi diagram from section
 * [TOUR2010b].2 and the iteration from section [TOUR2010b].3, where the vertices of the boundary
 * do not move. The mesh is not refined again after it, so the bound of the angles of the first
 * stage is not guaranteed.
 *
 * See `_LloydMethod.h`, `_LloydIteration`, `_CentroidRelocation` and
 * `_BoundedVoronoiDiagram`.
 */
class OptimizedTriangulator : public RefinedTriangulator {
public:
    static constexpr int DEFAULT_LLOYD_ITERATIONS = 50;

    explicit OptimizedTriangulator(double edgeLength = 0.0, int targetTriangleCount = DEFAULT_TRIANGLE_COUNT,
        int lloydIterations = DEFAULT_LLOYD_ITERATIONS);

protected:
    void buildMesh(const java::ArrayList<_BoundaryEdge>& boundary, const _InteriorConstraints& interior,
        _ConstrainedMesh& mesh) const override;

private:
    const int lloydIterations;
};

#endif
