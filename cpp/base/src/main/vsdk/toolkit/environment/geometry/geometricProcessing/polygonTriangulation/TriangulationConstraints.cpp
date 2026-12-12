#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/TriangulationConstraints.h"

TriangulationConstraints::TriangulationConstraints()
    : segmentStarts()
    , segmentEnds()
    , points()
{
}

int
TriangulationConstraints::addSegment(double x0, double y0, double x1, double y1)
{
    segmentStarts.add(Vector2Dd(x0, y0));
    segmentEnds.add(Vector2Dd(x1, y1));
    return static_cast<int>(segmentStarts.size()) - 1;
}

int
TriangulationConstraints::addPoint(double x, double y)
{
    points.add(Vector2Dd(x, y));
    return static_cast<int>(points.size()) - 1;
}

bool
TriangulationConstraints::isEmpty() const
{
    return segmentStarts.isEmpty() && points.isEmpty();
}

int
TriangulationConstraints::getSegmentCount() const
{
    return static_cast<int>(segmentStarts.size());
}

const Vector2Dd&
TriangulationConstraints::getSegmentStart(int segmentIndex) const
{
    return segmentStarts.get(segmentIndex);
}

const Vector2Dd&
TriangulationConstraints::getSegmentEnd(int segmentIndex) const
{
    return segmentEnds.get(segmentIndex);
}

const Vector2Dd&
TriangulationConstraints::getSegmentVertex(int segmentIndex, int end) const
{
    return end == 0 ? segmentStarts.get(segmentIndex) : segmentEnds.get(segmentIndex);
}

int
TriangulationConstraints::getPointCount() const
{
    return static_cast<int>(points.size());
}

const Vector2Dd&
TriangulationConstraints::getPoint(int pointIndex) const
{
    return points.get(pointIndex);
}
