#ifndef __POLYGON_TRIANGULATOR__
#define __POLYGON_TRIANGULATOR__

#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/PolygonTriangulation.h"

class Polygon2D;
class TriangulationConstraints;

/**
Common interface of the triangulation methods. The parameters of a method, if
it has any, are given to its constructor.
*/
class PolygonTriangulator {
  public:
    virtual ~PolygonTriangulator() {}

    /**
    Covers the interior of the polygon with triangles. The loops are closed
    contours, in any orientation. A contour inside of another one is a hole,
    and so on alternately. Each method tells which polygons it supports.
    */
    virtual PolygonTriangulation triangulate(const Polygon2D& polygon) const = 0;

    /**
    The same, with segments that must be edges of the result and points that
    must be vertices of it, inside of the polygon. Without constraints, the
    result is the one of `triangulate(polygon)`. Each method tells which
    constraints it supports: the ones that it does not are ignored.
    */
    virtual PolygonTriangulation triangulate(const Polygon2D& polygon,
        const TriangulationConstraints& constraints) const = 0;
};

#endif
