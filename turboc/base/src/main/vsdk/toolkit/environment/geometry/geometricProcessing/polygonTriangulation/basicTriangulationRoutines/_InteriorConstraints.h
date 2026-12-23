#ifndef INTERIOR_CONSTRAINTS_H
#define INTERIOR_CONSTRAINTS_H

#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/_ConstrainedMesh.h"

// Edges and vertices that a mesh must have inside of its domain, besides its boundary: the parts
// of the constraint segments that are not on the boundary, and the constraint points.
class _InteriorConstraints {
private:
    ArrayList<_BoundaryEdge> edges;
    ArrayList<Vector2Dd> points;

public:
    // Without constraints.
    _InteriorConstraints() : edges(), points() {}

    _InteriorConstraints(const ArrayList<_BoundaryEdge>& interiorEdges,
        const ArrayList<Vector2Dd>& interiorPoints)
        : edges(interiorEdges)
        , points(interiorPoints)
    {
    }

    const ArrayList<_BoundaryEdge>& getEdges() const { return edges; }
    const ArrayList<Vector2Dd>& getPoints() const { return points; }
    BOOLEAN isEmpty() const { return edges.isEmpty() && points.isEmpty(); }
};

#endif
