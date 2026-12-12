#ifndef INTERIOR_CONSTRAINTS_H
#define INTERIOR_CONSTRAINTS_H

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/_ConstrainedMesh.h"

// Edges and vertices that a mesh must have inside of its domain, besides its boundary: the parts
// of the constraint segments that are not on the boundary, and the constraint points.
class _InteriorConstraints {
private:
    java::ArrayList<_BoundaryEdge> edges;
    java::ArrayList<Vector2Dd> points;

public:
    // Without constraints.
    _InteriorConstraints() : edges(), points() {}

    _InteriorConstraints(const java::ArrayList<_BoundaryEdge>& edges, const java::ArrayList<Vector2Dd>& points)
        : edges(edges)
        , points(points)
    {
    }

    const java::ArrayList<_BoundaryEdge>& getEdges() const { return edges; }
    const java::ArrayList<Vector2Dd>& getPoints() const { return points; }
    bool isEmpty() const { return edges.isEmpty() && points.isEmpty(); }
};

#endif
