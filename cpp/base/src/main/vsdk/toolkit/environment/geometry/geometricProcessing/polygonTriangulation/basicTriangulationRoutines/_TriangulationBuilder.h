#ifndef TRIANGULATION_BUILDER_H
#define TRIANGULATION_BUILDER_H

#include "java/util/ArrayList.h"
#include "java/util/TreeMap.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/PolygonTriangulation.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/_ConstraintPiece.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/_PlanarPointKey.h"

class Polygon2D;
class TriangulationConstraints;
class _ConstraintArrangement;

// Builds a `PolygonTriangulation` from triangles given by the positions of their vertices: the
// vertices of the polygon and the ones of the constraints come first, and a vertex at the position
// of an earlier one takes its index.
class _TriangulationBuilder {
private:
    PolygonTriangulation result;
    java::TreeMap<_PlanarPointKey, int> indices;

    // For each triangle, the edges that may be on a segment: bit i for the edge from corner i
    java::ArrayList<int> candidateEdges;

    // Relative distance from a point to a piece under which the point is on it.
    static const double PIECE_TOLERANCE;

    static bool isOnPiece(const Vector2Dd& point, const _ConstraintPiece& piece);

    static void markEdges(PolygonTriangulation& triangulation, const java::ArrayList<_ConstraintPiece>& pieces,
        const java::ArrayList<int>& candidateEdges);

public:
    _TriangulationBuilder(const Polygon2D& polygon, const TriangulationConstraints& constraints,
        const _ConstraintArrangement& arrangement);

    // Index of the vertex at the position, which is added if there is not one yet.
    int indexOf(const Vector2Dd& position);

    // The vertices must be counterclockwise. Any of its edges may be on a segment.
    void addTriangle(const Vector2Dd& a, const Vector2Dd& b, const Vector2Dd& c);

    // Only the edges of the mask may be on a segment: bit i for the edge from corner i.
    void addTriangle(const Vector2Dd& a, const Vector2Dd& b, const Vector2Dd& c, int candidateEdgeMask);

    // The result, with the edges on the boundary and on the pieces marked.
    PolygonTriangulation build(const java::ArrayList<_ConstraintPiece>& pieces);

    // Marks the triangle edges on the boundary (the ones of only one triangle), and the ones whose
    // vertices are on a piece, with its segment. All the edges are candidates.
    static void markEdges(PolygonTriangulation& triangulation, const java::ArrayList<_ConstraintPiece>& pieces);
};

#endif
