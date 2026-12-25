#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/element/Vertex2D.h"
#include "vsdk/toolkit/environment/geometry/surface/polygon/Polygon2D.h"
#include "vsdk/toolkit/environment/geometry/surface/polygon/_Polygon2DContour.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/PolygonTriangulation.h"

PolygonTriangulation::PolygonTriangulation(const Polygon2D& polygon)
    : vertices()
    , inputVertexCount(0)
    , constraintVertexCount(0)
    , triangleIndices()
    , segmentVertexIndices()
    , pointVertexIndices()
    , triangleEdgeSegments()
    , triangleEdgeBoundaries()
{
    for (long int i = 0; i < polygon.getLoops().size(); ++i) {
        const ArrayList<Vertex2D>& loop = polygon.getLoops().get(i)->getVertices();
        for (long int j = 0; j < loop.size(); ++j) {
            vertices.add(Vector2Dd(loop.get(j).getX(), loop.get(j).getY()));
        }
    }
    inputVertexCount = vertices.size();
}

int
PolygonTriangulation::addVertex(const Vector2Dd& vertex)
{
    vertices.add(vertex);
    return ((int)(vertices.size())) - 1;
}

void
PolygonTriangulation::addTriangle(int vertexIndex0, int vertexIndex1, int vertexIndex2)
{
    triangleIndices.add(vertexIndex0);
    triangleIndices.add(vertexIndex1);
    triangleIndices.add(vertexIndex2);
    for (int i = 0; i < 3; ++i) {
        triangleEdgeSegments.add(-1);
        triangleEdgeBoundaries.add(FALSE);
    }
}

void
PolygonTriangulation::setConstraintCounts(int segmentCount, int pointCount)
{
    segmentVertexIndices.clear();
    pointVertexIndices.clear();
    int i;
    for (i = 0; i < 2 * segmentCount; ++i) {
        segmentVertexIndices.add(-1);
    }
    for (i = 0; i < pointCount; ++i) {
        pointVertexIndices.add(-1);
    }
}

void
PolygonTriangulation::setConstraintVertexCount(long int count)
{
    constraintVertexCount = count;
}

void
PolygonTriangulation::setSegmentVertexIndex(int segmentIndex, int end, int vertexIndex)
{
    segmentVertexIndices.set(2 * segmentIndex + end, vertexIndex);
}

void
PolygonTriangulation::setPointVertexIndex(int pointIndex, int vertexIndex)
{
    pointVertexIndices.set(pointIndex, vertexIndex);
}

void
PolygonTriangulation::setTriangleEdgeSegment(long int triangleIndex, int corner, int segmentIndex)
{
    triangleEdgeSegments.set(3 * triangleIndex + corner, segmentIndex);
}

void
PolygonTriangulation::setTriangleEdgeOnBoundary(long int triangleIndex, int corner, BOOLEAN isOnBoundary)
{
    triangleEdgeBoundaries.set(3 * triangleIndex + corner, isOnBoundary);
}

long int
PolygonTriangulation::getInputVertexCount() const
{
    return inputVertexCount;
}

long int
PolygonTriangulation::getConstraintVertexCount() const
{
    return constraintVertexCount;
}

long int
PolygonTriangulation::getVertexCount() const
{
    return vertices.size();
}

long int
PolygonTriangulation::getTriangleCount() const
{
    return triangleIndices.size() / 3;
}

const Vector2Dd&
PolygonTriangulation::getVertex(long int vertexIndex) const
{
    return vertices.get(vertexIndex);
}

int
PolygonTriangulation::getTriangleVertexIndex(long int triangleIndex, int corner) const
{
    return triangleIndices.get(3 * triangleIndex + corner);
}

const Vector2Dd&
PolygonTriangulation::getTriangleVertex(long int triangleIndex, int corner) const
{
    return vertices.get(getTriangleVertexIndex(triangleIndex, corner));
}

double
PolygonTriangulation::computeSignedArea(long int triangleIndex) const
{
    const Vector2Dd& a = getTriangleVertex(triangleIndex, 0);
    const Vector2Dd& b = getTriangleVertex(triangleIndex, 1);
    const Vector2Dd& c = getTriangleVertex(triangleIndex, 2);
    return ((b.x() - a.x()) * (c.y() - a.y()) - (b.y() - a.y()) * (c.x() - a.x())) / 2.0;
}

int
PolygonTriangulation::getSegmentVertexIndex(int segmentIndex, int end) const
{
    return segmentVertexIndices.get(2 * segmentIndex + end);
}

int
PolygonTriangulation::getPointVertexIndex(int pointIndex) const
{
    return pointVertexIndices.get(pointIndex);
}

BOOLEAN
PolygonTriangulation::isTriangleEdgeOnBoundary(long int triangleIndex, int corner) const
{
    return triangleEdgeBoundaries.get(3 * triangleIndex + corner);
}

int
PolygonTriangulation::getTriangleEdgeSegment(long int triangleIndex, int corner) const
{
    return triangleEdgeSegments.get(3 * triangleIndex + corner);
}
