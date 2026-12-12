#ifndef CONSTRAINED_MESH_TRIANGULATOR_H
#define CONSTRAINED_MESH_TRIANGULATOR_H

#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/PolygonTriangulator.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/_ConstrainedMesh.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/_InteriorConstraints.h"

// What the methods based on a constrained Delaunay triangulation have in common.
// They support any polygon: its interior is defined by the even-odd rule, so holes,
// islands and contours that cross or overlap are allowed. Vertices are added where
// contours cross. The classification of holes of Polygon2D is not used. All the
// constraints are supported.
class _ConstrainedMeshTriangulator : public PolygonTriangulator {
public:
    PolygonTriangulation triangulate(const Polygon2D& polygon) const override;
    PolygonTriangulation triangulate(const Polygon2D& polygon,
        const TriangulationConstraints& constraints) const override;

protected:
    // Triangulates the region enclosed by the boundary, which is not empty, with the
    // interior constraints, and marks its faces as being in the domain. The mesh is new.
    virtual void buildMesh(const java::ArrayList<_BoundaryEdge>& boundary,
        const _InteriorConstraints& interior, _ConstrainedMesh& mesh) const = 0;

private:
    static PolygonTriangulation exportInterior(const Polygon2D& polygon, const _ConstrainedMesh& mesh);
};

#endif
