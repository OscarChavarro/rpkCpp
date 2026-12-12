// References:
// [BOIS2002] Boissonnat, J.-D. et al. "Triangulations in CGAL". Computational
//     Geometry 22(1-3), 2002, pp. 5-19.
// [LEE1986] Lee, D. T. and Lin, A. K. "Generalized Delaunay Triangulation for
//     Planar Graphs". Discrete & Computational Geometry 1, 1986, pp. 201-217.
// [CHEW1987] Chew, L. P. "Constrained Delaunay Triangulations". Proc. 3rd
//     Annual Symposium on Computational Geometry, ACM, 1987, pp. 215-222.
// [SHEW2015] Shewchuk, J. R. and Brown, B. C. "Fast Segment Insertion and
//     Incremental Construction of Constrained Delaunay Triangulations".
//     Computational Geometry 48(8), 2015, pp. 554-574.

#ifndef DELAUNAY_TRIANGULATOR_H
#define DELAUNAY_TRIANGULATOR_H

#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/_ConstrainedMeshTriangulator.h"

/**
 * Constrained Delaunay triangulation, as defined in section [LEE1986].2 (definition 2, where it is
 * called generalized), [CHEW1987] (pages 215 and 216) and section [BOIS2002].2.1. No vertices are
 * added, except where the contours cross each other.
 *
 * From theorem 1 and corollary 1 of section [LEE1986].2, its smallest angle is the largest one
 * among all the triangulations with the same vertices and boundary. It may still be very small,
 * because it depends on the polygon: see `RefinedTriangulator`.
 *
 * The edges of the boundary are inserted one by one, as described in section [SHEW2015].1. The
 * algorithms of the other articles are not used: the one of section [LEE1986].3, that filters the
 * visibility graph in quadratic time, the one of section [LEE1986].4, that divides a simple polygon
 * and merges its parts, and the divide and conquer of [CHEW1987]. See `_ConstrainedTriangulation2`
 * for the insertion of the edges, and `_ConstrainedDelaunayTriangulation2` for the Delaunay
 * property.
 */
class DelaunayTriangulator : public _ConstrainedMeshTriangulator {
protected:
    void buildMesh(const java::ArrayList<_BoundaryEdge>& boundary, const _InteriorConstraints& interior,
        _ConstrainedMesh& mesh) const override;
};

#endif
