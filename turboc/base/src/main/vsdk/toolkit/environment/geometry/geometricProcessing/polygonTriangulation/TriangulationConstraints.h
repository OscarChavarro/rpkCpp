#ifndef __TRIANGULATION_CONSTRAINTS__
#define __TRIANGULATION_CONSTRAINTS__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector2Dd.h"

/**
Segments and points that must be edges and vertices of a triangulation, in the
coordinates of the polygon. They do not change its interior: the parts of a
segment, and the points, that lie outside of the polygon are ignored, and a
closed loop of segments does not make a hole. Segments that cross each other,
or cross the boundary, get a vertex where they do. A zero-length segment is a
point.
*/
class TriangulationConstraints {
  private:
    ArrayList<Vector2Dd> segmentStarts;
    ArrayList<Vector2Dd> segmentEnds;
    ArrayList<Vector2Dd> points;

  public:
    TriangulationConstraints();

    /// Returns the index of the new segment.
    int addSegment(double x0, double y0, double x1, double y1);

    /// Returns the index of the new point.
    int addPoint(double x, double y);

    /// Whether there are no segments and no points.
    BOOLEAN isEmpty() const;

    int getSegmentCount() const;
    const Vector2Dd& getSegmentStart(int segmentIndex) const;
    const Vector2Dd& getSegmentEnd(int segmentIndex) const;

    /// The end is 0 for the start of the segment, and 1 for its end.
    const Vector2Dd& getSegmentVertex(int segmentIndex, int end) const;

    int getPointCount() const;
    const Vector2Dd& getPoint(int pointIndex) const;
};

#endif
