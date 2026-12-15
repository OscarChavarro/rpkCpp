#ifndef __PLANAR_CLIPPING__
#define __PLANAR_CLIPPING__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector2Dd.h"
#include "vsdk/toolkit/environment/geometry/surface/polygon/Polygon2D.h"

/**
The 2D operations of the discontinuity location that the Weiler-Atherton
clipper does not do: segments and convex polygons against a convex polygon
(the receiver patch), segments against a general polygon (a shadow region,
with holes, even-odd rule), and conversions to and from Polygon2D. Convex
polygons are counter clockwise. Stateless.
*/
class PlanarClipping {
  private:
    static constexpr int MAXIMUM_CUTS = 512;

    static double cross(const Vector2Dd &a, const Vector2Dd &b);
    static double distanceToSegment(const Vector2Dd &p, const Vector2Dd &a, const Vector2Dd &b);
    static bool lexicographicallyBefore(const Vector2Dd &a, const Vector2Dd &b);

  public:
    /** Twice the signed area: positive for a counter clockwise polygon */
    static double doubleSignedArea(const java::ArrayList<Vector2Dd> &polygon);

    /** Reverses the polygon when it is clockwise */
    static void makeCounterClockwise(java::ArrayList<Vector2Dd> *polygon);

    /**
    Clips the segment ab to the convex polygon (Cyrus-Beck). Returns false
    when nothing of it is left
    */
    static bool clipSegmentToConvex(
        const java::ArrayList<Vector2Dd> &convex,
        Vector2Dd *a,
        Vector2Dd *b,
        double tolerance);

    /**
    The convex hull of the points, counter clockwise, without collinear
    points (Andrew's monotone chain); fewer than 3 points when they are
    collinear
    */
    static void convexHull(const java::ArrayList<Vector2Dd> &points, java::ArrayList<Vector2Dd> *hull);

    /** Sutherland-Hodgman clip of a polygon by a convex polygon */
    static void clipToConvex(
        const java::ArrayList<Vector2Dd> &subject,
        const java::ArrayList<Vector2Dd> &convex,
        java::ArrayList<Vector2Dd> *clipped);

    /** Whether the segment, inside the convex polygon, lies on one of its edges (on the line of the edge) */
    static bool liesOnConvexBoundary(
        const java::ArrayList<Vector2Dd> &convex,
        const Vector2Dd &a,
        const Vector2Dd &b,
        double tolerance);

    /** 1 inside, 0 on the boundary (within tolerance), -1 outside; even-odd over all loops */
    static int classifyPoint(const Polygon2D &polygon, const Vector2Dd &point, double tolerance);

    /** Whether the polygon has a loop with 3 vertices or more */
    static bool hasArea(const Polygon2D &polygon);

    /**
    The pieces of the segment ab that lie in the closed polygon (inside or
    on its boundary), appended as pairs of points
    */
    static void clipSegmentToClosedPolygon(
        const Polygon2D &polygon,
        const Vector2Dd &a,
        const Vector2Dd &b,
        double tolerance,
        java::ArrayList<Vector2Dd> *pieces);

    /** Fills a new polygon (one empty loop, as constructed) with one loop of the points */
    static void setPolygon(const java::ArrayList<Vector2Dd> &points, Polygon2D *target);

    /** Fills a new polygon (one empty loop, as constructed) with the loops of source with 3 vertices or more */
    static void copyPolygon(const Polygon2D &source, Polygon2D *target);

    /**
    Fills a new polygon with the loops of source cleaned for the
    Weiler-Atherton clipper: without vertices closer than mergeDistance to the
    previous one, without collinear vertices (spikes included), and without
    the loops left with less than 3 vertices or thinner than minimumWidth
    (2 area / perimeter)
    */
    static void sanitizePolygon(const Polygon2D &source, double mergeDistance, double minimumWidth, Polygon2D *target);
};

#endif
