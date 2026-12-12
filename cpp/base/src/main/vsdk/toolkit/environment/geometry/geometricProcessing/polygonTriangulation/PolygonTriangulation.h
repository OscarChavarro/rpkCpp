#ifndef __POLYGON_TRIANGULATION__
#define __POLYGON_TRIANGULATION__

#include "java/util/ArrayList.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/linealAlgebra/Vector2Dd.h"

class Polygon2D;

/**
Triangles that cover the interior of a polygon. The vertices of the polygon
come first, loop by loop, so that their indices are the ones of the polygon.
When there are constraints (see `TriangulationConstraints`), the ends of their
segments and their points that lie in the polygon, or on its boundary, follow
them, in that order. The vertices that the triangulation method adds, if any,
come last. A vertex at the position of an earlier one takes its index.
*/
class PolygonTriangulation {
  private:
    java::ArrayList<Vector2Dd> vertices;
    long int inputVertexCount;
    long int constraintVertexCount;

    // Three vertices per triangle
    java::ArrayList<int> triangleIndices;

    // Two per segment, and one per point: -1 for the ones outside of the polygon
    java::ArrayList<int> segmentVertexIndices;
    java::ArrayList<int> pointVertexIndices;

    // One per corner of each triangle, for the edge that starts at it
    java::ArrayList<int> triangleEdgeSegments;
    java::ArrayList<bool> triangleEdgeBoundaries;

  public:
    /// It has the vertices of the polygon, and no triangles.
    explicit PolygonTriangulation(const Polygon2D& polygon);

    /// Returns the index of the new vertex.
    int addVertex(const Vector2Dd& vertex);

    /// The vertices must be counterclockwise in a y-up coordinate system.
    void addTriangle(int vertexIndex0, int vertexIndex1, int vertexIndex2);

    /// Gives room for the vertex indices of the constraints, all -1.
    void setConstraintCounts(int segmentCount, int pointCount);

    /// The vertices of the constraints are the last ones added before calling it.
    void setConstraintVertexCount(long int count);

    void setSegmentVertexIndex(int segmentIndex, int end, int vertexIndex);
    void setPointVertexIndex(int pointIndex, int vertexIndex);
    void setTriangleEdgeSegment(long int triangleIndex, int corner, int segmentIndex);
    void setTriangleEdgeOnBoundary(long int triangleIndex, int corner, bool isOnBoundary);

    /// Number of vertices of the polygon.
    long int getInputVertexCount() const;

    /// Number of vertices of the constraints, that follow the ones of the polygon.
    long int getConstraintVertexCount() const;

    long int getVertexCount() const;
    long int getTriangleCount() const;
    const Vector2Dd& getVertex(long int vertexIndex) const;

    /// The corner is 0, 1 or 2.
    int getTriangleVertexIndex(long int triangleIndex, int corner) const;
    const Vector2Dd& getTriangleVertex(long int triangleIndex, int corner) const;

    /// Positive for counterclockwise triangles.
    double computeSignedArea(long int triangleIndex) const;

    /**
    Vertex at an end (0 for the start, 1 for the end) of a constraint segment,
    or -1 if it lies outside of the polygon.
    */
    int getSegmentVertexIndex(int segmentIndex, int end) const;

    /// Vertex of a constraint point, or -1 if it lies outside of the polygon.
    int getPointVertexIndex(int pointIndex) const;

    /**
    Whether the edge from the corner to the next one (corner + 1, modulo 3) is
    on the boundary of the triangulated region: it is the side of only one
    triangle.
    */
    bool isTriangleEdgeOnBoundary(long int triangleIndex, int corner) const;

    /**
    Constraint segment on which the edge from the corner to the next one lies,
    the lowest one when several overlap there, or -1.
    */
    int getTriangleEdgeSegment(long int triangleIndex, int corner) const;
};

#endif
