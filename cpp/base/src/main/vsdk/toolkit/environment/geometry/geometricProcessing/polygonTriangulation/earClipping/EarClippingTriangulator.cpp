#include "java/lang/Double.h"
#include <cmath>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/VSDKFatalException.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/contourHierarchy/_FilledRegion.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/contourHierarchy/_FilledRegionFinder.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/contourHierarchy/_IndexedVertex.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/earClipping/EarClippingTriangulator.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/TriangulationConstraints.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/_ConstrainedFaceTriangulator.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/_TriangulationBuilder.h"

static const double EPSILON = 1.0e-9;

static double minValue(double a, double b)
{
    return (b < a) ? b : a;
}

static double maxValue(double a, double b)
{
    return (a < b) ? b : a;
}

static double cross(const _IndexedVertex &a, const _IndexedVertex &b,
    const _IndexedVertex &c)
{
    return (b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x);
}

static double squaredDistance(const _IndexedVertex &a, const _IndexedVertex &b)
{
    const double dx = a.x - b.x;
    const double dy = a.y - b.y;
    return dx * dx + dy * dy;
}

static bool rangesOverlap(double a0, double a1, double b0, double b1)
{
    const double minA = minValue(a0, a1);
    const double maxA = maxValue(a0, a1);
    const double minB = minValue(b0, b1);
    const double maxB = maxValue(b0, b1);
    return maxValue(minA, minB) <= minValue(maxA, maxB) + EPSILON;
}

static bool segmentsIntersectProperly(const _IndexedVertex &a, const _IndexedVertex &b,
    const _IndexedVertex &c, const _IndexedVertex &d)
{
    if (_FilledRegionFinder::samePoint(a, c) || _FilledRegionFinder::samePoint(a, d) || _FilledRegionFinder::samePoint(b, c) ||
        _FilledRegionFinder::samePoint(b, d)) {
        return false;
    }

    const double abC = cross(a, b, c);
    const double abD = cross(a, b, d);
    const double cdA = cross(c, d, a);
    const double cdB = cross(c, d, b);

    if (std::abs(abC) <= EPSILON && std::abs(abD) <= EPSILON &&
        std::abs(cdA) <= EPSILON && std::abs(cdB) <= EPSILON) {
        return rangesOverlap(a.x, b.x, c.x, d.x) &&
            rangesOverlap(a.y, b.y, c.y, d.y);
    }

    return ((abC > EPSILON && abD < -EPSILON) ||
               (abC < -EPSILON && abD > EPSILON)) &&
        ((cdA > EPSILON && cdB < -EPSILON) ||
            (cdA < -EPSILON && cdB > EPSILON));
}

static bool segmentCrossesAnyEdge(const _IndexedVertex &a, const _IndexedVertex &b,
    const java::ArrayList<_IndexedVertex> &boundary, int allowedVertexIndex)
{
    for (size_t i = 0; i < static_cast<size_t>(boundary.size()); i++) {
        const _IndexedVertex &edgeStart = boundary.get(i);
        const _IndexedVertex &edgeEnd = boundary.get((i + 1) % boundary.size());

        if (!_FilledRegionFinder::samePoint(a, edgeStart) && !_FilledRegionFinder::samePoint(b, edgeStart) &&
            _FilledRegionFinder::pointOnSegment(edgeStart.x, edgeStart.y, a, b)) {
            return true;
        }

        if (allowedVertexIndex >= 0) {
            const _IndexedVertex &allowed = boundary.get(allowedVertexIndex);
            if (edgeStart.originalIndex == allowed.originalIndex ||
                edgeEnd.originalIndex == allowed.originalIndex) {
                continue;
            }
        }

        if (segmentsIntersectProperly(a, b, edgeStart, edgeEnd)) {
            return true;
        }
    }
    return false;
}

static bool segmentCrossesBoundary(const _IndexedVertex &a, const _IndexedVertex &b,
    const java::ArrayList<_IndexedVertex> &polygon, int polygonVertexIndex,
    const java::ArrayList<_IndexedVertex> &hole, int holeVertexIndex)
{
    if (segmentCrossesAnyEdge(a, b, polygon, polygonVertexIndex)) {
        return true;
    }
    return segmentCrossesAnyEdge(a, b, hole, holeVertexIndex);
}

static int findRightmostVertexIndex(const java::ArrayList<_IndexedVertex> &contour)
{
    int bestIndex = 0;
    _IndexedVertex bestVertex = contour.get(0);
    for (size_t i = 1; i < static_cast<size_t>(contour.size()); i++) {
        const _IndexedVertex &candidate = contour.get(i);
        if (candidate.x > bestVertex.x + EPSILON ||
            (std::abs(candidate.x - bestVertex.x) <= EPSILON &&
                candidate.y < bestVertex.y)) {
            bestVertex = candidate;
            bestIndex = static_cast<int>(i);
        }
    }
    return bestIndex;
}

static bool hasRepeatedVertex(const _IndexedVertex &a, const _IndexedVertex &b,
    const _IndexedVertex &c)
{
    return a.originalIndex == b.originalIndex ||
        b.originalIndex == c.originalIndex ||
        a.originalIndex == c.originalIndex;
}

static bool pointInTriangle(const _IndexedVertex &a, const _IndexedVertex &b,
    const _IndexedVertex &c, const _IndexedVertex &p)
{
    if (_FilledRegionFinder::samePoint(a, p) || _FilledRegionFinder::samePoint(b, p) || _FilledRegionFinder::samePoint(c, p)) {
        return false;
    }

    const double ab = cross(a, b, p);
    const double bc = cross(b, c, p);
    const double ca = cross(c, a, p);
    const bool hasNegative = ab < -EPSILON || bc < -EPSILON || ca < -EPSILON;
    const bool hasPositive = ab > EPSILON || bc > EPSILON || ca > EPSILON;
    return !(hasNegative && hasPositive);
}

static void simplifyCollinearVertices(java::ArrayList<_IndexedVertex> &polygon)
{
    bool removed;
    do {
        removed = false;
        if (polygon.size() <= 3) {
            return;
        }
        for (size_t i = 0; i < static_cast<size_t>(polygon.size()); i++) {
            const _IndexedVertex &previous =
                polygon.get((i + polygon.size() - 1) % polygon.size());
            const _IndexedVertex &current = polygon.get(i);
            const _IndexedVertex &next = polygon.get((i + 1) % polygon.size());
            if (_FilledRegionFinder::samePoint(previous, current) || _FilledRegionFinder::samePoint(current, next)) {
                polygon.remove(static_cast<long>(i));
                removed = true;
                break;
            }
        }
    }
    while (removed);
}

static bool earClipSimplePolygon(const java::ArrayList<_IndexedVertex> &polygon,
    java::ArrayList<EarClippingTriangulator::Triangle> &output)
{
    java::ArrayList<_IndexedVertex> work = _FilledRegionFinder::removeConsecutiveDuplicates(polygon);
    simplifyCollinearVertices(work);
    if (work.size() < 3) {
        return true;
    }

    if (_FilledRegionFinder::signedArea(work) < 0.0) {
        _FilledRegionFinder::reverse(work);
    }

    long guard = work.size() * work.size();
    while (work.size() > 3 && guard-- > 0) {
        bool clippedEar = false;

        for (size_t i = 0; i < static_cast<size_t>(work.size()); i++) {
            const _IndexedVertex &previous =
                work.get((i + work.size() - 1) % work.size());
            const _IndexedVertex &current = work.get(i);
            const _IndexedVertex &next = work.get((i + 1) % work.size());

            if (cross(previous, current, next) <= EPSILON) {
                continue;
            }
            if (hasRepeatedVertex(previous, current, next)) {
                continue;
            }

            bool containsOtherVertex = false;
            for (size_t j = 0; j < static_cast<size_t>(work.size()); j++) {
                if (j == i || j == (i + 1) % work.size() ||
                    j == (i + work.size() - 1) % work.size()) {
                    continue;
                }
                if (pointInTriangle(previous, current, next, work.get(j))) {
                    containsOtherVertex = true;
                    break;
                }
            }
            if (containsOtherVertex) {
                continue;
            }

            EarClippingTriangulator::Triangle triangle;
            triangle.add(previous.originalIndex);
            triangle.add(current.originalIndex);
            triangle.add(next.originalIndex);
            output.add(triangle);

            work.remove(static_cast<long>(i));
            simplifyCollinearVertices(work);
            clippedEar = true;
            break;
        }

        if (!clippedEar) {
            return false;
        }
    }

    if (work.size() == 3 &&
        !hasRepeatedVertex(work.get(0), work.get(1), work.get(2)) &&
        std::abs(cross(work.get(0), work.get(1), work.get(2))) > EPSILON) {
        EarClippingTriangulator::Triangle triangle;
        triangle.add(work.get(0).originalIndex);
        triangle.add(work.get(1).originalIndex);
        triangle.add(work.get(2).originalIndex);
        output.add(triangle);
        return true;
    }

    return work.size() == 0 || work.size() < 3;
}

static int findRightmostHoleIndex(
    const java::ArrayList< java::ArrayList<_IndexedVertex> > &holes)
{
    int bestHoleIndex = 0;
    _IndexedVertex bestVertex = holes.get(0).get(findRightmostVertexIndex(holes.get(0)));

    for (size_t holeIndex = 1; holeIndex < static_cast<size_t>(holes.size()); holeIndex++) {
        const _IndexedVertex &candidate =
            holes.get(holeIndex).get(findRightmostVertexIndex(holes.get(holeIndex)));
        if (candidate.x > bestVertex.x + EPSILON ||
            (std::abs(candidate.x - bestVertex.x) <= EPSILON &&
                candidate.y < bestVertex.y)) {
            bestVertex = candidate;
            bestHoleIndex = static_cast<int>(holeIndex);
        }
    }
    return bestHoleIndex;
}

/*
A vertex with a previous bridge is repeated in the polygon. Each copy has
its own piece of the interior around it, so the new bridge has to leave
from the copy whose piece it goes through. The polygon is
counterclockwise.
*/
static bool startsInsidePolygon(const java::ArrayList<_IndexedVertex> &polygon,
    long vertexIndex, const _IndexedVertex &target)
{
    const _IndexedVertex &previous =
        polygon.get((vertexIndex + polygon.size() - 1) % polygon.size());
    const _IndexedVertex &current = polygon.get(vertexIndex);
    const _IndexedVertex &next = polygon.get((vertexIndex + 1) % polygon.size());
    const bool leftOfNext = cross(current, next, target) > EPSILON;
    const bool leftOfPrevious = cross(previous, current, target) > EPSILON;

    if (cross(previous, current, next) >= 0.0) {
        return leftOfNext && leftOfPrevious;
    }
    return leftOfNext || leftOfPrevious;
}

static int findVisibleBridgeVertex(const java::ArrayList<_IndexedVertex> &polygon,
    const java::ArrayList<_IndexedVertex> &hole, int holeVertexIndex,
    const java::ArrayList< java::ArrayList<_IndexedVertex> > &remainingHoles)
{
    const _IndexedVertex &holeVertex = hole.get(holeVertexIndex);
    int bestPolygonVertexIndex = -1;
    double bestDistanceSquared = java::Double::POSITIVE_INFINITY;

    for (size_t polygonVertexIndex = 0;
         polygonVertexIndex < static_cast<size_t>(polygon.size()); polygonVertexIndex++) {
        const _IndexedVertex &polygonVertex = polygon.get(polygonVertexIndex);
        if (!startsInsidePolygon(polygon, static_cast<long>(polygonVertexIndex), holeVertex)) {
            continue;
        }
        if (segmentCrossesBoundary(holeVertex, polygonVertex, polygon,
                static_cast<int>(polygonVertexIndex), hole, holeVertexIndex)) {
            continue;
        }

        bool crossesRemainingHole = false;
        for (size_t holeIndex = 0; holeIndex < static_cast<size_t>(remainingHoles.size());
             holeIndex++) {
            if (segmentCrossesAnyEdge(holeVertex, polygonVertex,
                    remainingHoles.get(holeIndex), -1)) {
                crossesRemainingHole = true;
                break;
            }
        }
        if (crossesRemainingHole) {
            continue;
        }

        const double midX = (holeVertex.x + polygonVertex.x) * 0.5;
        const double midY = (holeVertex.y + polygonVertex.y) * 0.5;
        if (!_FilledRegionFinder::containsPoint(polygon, midX, midY)) {
            continue;
        }
        if (_FilledRegionFinder::containsPoint(hole, midX, midY)) {
            continue;
        }

        const double distanceSquared =
            squaredDistance(holeVertex, polygonVertex);
        if (distanceSquared < bestDistanceSquared) {
            bestDistanceSquared = distanceSquared;
            bestPolygonVertexIndex = static_cast<int>(polygonVertexIndex);
        }
    }

    return bestPolygonVertexIndex;
}

static java::ArrayList<_IndexedVertex> bridgeHoleIntoPolygon(
    const java::ArrayList<_IndexedVertex> &polygon,
    const java::ArrayList<_IndexedVertex> &hole,
    const java::ArrayList< java::ArrayList<_IndexedVertex> > &remainingHoles,
    bool &ok)
{
    const int holeVertexIndex = findRightmostVertexIndex(hole);
    const _IndexedVertex &holeVertex = hole.get(holeVertexIndex);
    const int bridgePolygonVertexIndex = findVisibleBridgeVertex(
        polygon, hole, holeVertexIndex, remainingHoles);
    if (bridgePolygonVertexIndex < 0) {
        ok = false;
        return java::ArrayList<_IndexedVertex>();
    }

    java::ArrayList<_IndexedVertex> merged;
    long i;
    for (i = 0; i <= bridgePolygonVertexIndex; i++) {
        merged.add(polygon.get(i));
    }

    merged.add(holeVertex);
    for (size_t offset = 1; offset < static_cast<size_t>(hole.size()); offset++) {
        const int index =
            (holeVertexIndex + static_cast<int>(offset)) % static_cast<int>(hole.size());
        merged.add(hole.get(index));
    }
    merged.add(holeVertex);

    for (i = bridgePolygonVertexIndex; i < polygon.size(); i++) {
        merged.add(polygon.get(i));
    }

    ok = true;
    return _FilledRegionFinder::removeConsecutiveDuplicates(merged);
}

static bool triangulateFilledRegion(const _FilledRegion &region,
    java::ArrayList<EarClippingTriangulator::Triangle> &output)
{
    java::ArrayList<_IndexedVertex> polygon = region.getOuter();
    java::ArrayList< java::ArrayList<_IndexedVertex> > remainingHoles = region.getHoles();
    while (remainingHoles.size() > 0) {
        const int nextHoleIndex = findRightmostHoleIndex(remainingHoles);
        const java::ArrayList<_IndexedVertex> hole = remainingHoles.get(nextHoleIndex);
        remainingHoles.remove(nextHoleIndex);

        bool ok = false;
        polygon = bridgeHoleIntoPolygon(polygon, hole, remainingHoles, ok);
        if (!ok) {
            return false;
        }
    }

    return earClipSimplePolygon(polygon, output);
}

PolygonTriangulation EarClippingTriangulator::triangulate(
    const Polygon2D &input) const
{
    java::ArrayList<Triangle> triangles;
    int triangleCount = 0;
    triangulate(input, triangles, triangleCount);

    PolygonTriangulation triangulation(input);
    for (int i = 0; i < triangleCount; ++i) {
        const Triangle &triangle = triangles.get(i);
        triangulation.addTriangle(triangle.get(0), triangle.get(1),
                                  triangle.get(2));
    }
    _TriangulationBuilder::markEdges(triangulation,
                                     java::ArrayList<_ConstraintPiece>());
    return triangulation;
}

PolygonTriangulation EarClippingTriangulator::triangulate(
    const Polygon2D &input, const TriangulationConstraints &constraints) const {
    if (constraints.isEmpty()) {
        return triangulate(input);
    }
    return _ConstrainedFaceTriangulator::triangulate(*this, input, constraints);
}

void EarClippingTriangulator::triangulate(const Polygon2D &input,
    java::ArrayList<Triangle> &output, int &triangleCount) const
{
    java::ArrayList<_FilledRegion> regions;
    _FilledRegionFinder::find(input, regions);

    output.clear();
    for (long i = 0; i < regions.size(); i++) {
        if (!triangulateFilledRegion(regions.get(i), output)) {
            output.clear();
            throw VSDKFatalException(
                "The polygon has contours that cross, overlap or touch");
        }
    }
    triangleCount = static_cast<int>(output.size());
}
