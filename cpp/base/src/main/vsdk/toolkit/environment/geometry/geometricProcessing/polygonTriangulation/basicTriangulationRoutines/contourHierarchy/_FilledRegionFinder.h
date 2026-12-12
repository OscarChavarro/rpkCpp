#ifndef __FILLED_REGION_FINDER__
#define __FILLED_REGION_FINDER__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/environment/geometry/surface/polygon/Polygon2D.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/contourHierarchy/_ContourData.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/contourHierarchy/_FilledRegion.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/contourHierarchy/_IndexedVertex.h"

/**
Finds the pieces of the interior of a polygon from the nesting of its contours.
*/
class _FilledRegionFinder {
  public:
    /**
    A contour inside of another one is a hole, and so on alternately. The
    contours without area are ignored.
    @param regions receives the result
    */
    static void find(const Polygon2D &polygon,
        java::ArrayList<_FilledRegion> &regions);

    static bool containsPoint(const java::ArrayList<_IndexedVertex> &contour,
        double x, double y);
    static bool pointOnSegment(double x, double y, const _IndexedVertex &a,
        const _IndexedVertex &b);
    static bool samePoint(const _IndexedVertex &a, const _IndexedVertex &b);
    static double signedArea(const java::ArrayList<_IndexedVertex> &vertices);
    static java::ArrayList<_IndexedVertex> removeConsecutiveDuplicates(
        const java::ArrayList<_IndexedVertex> &polygon);
    static void reverse(java::ArrayList<_IndexedVertex> &vertices);

  private:
    static java::ArrayList<_IndexedVertex> prepareContour(
        const _ContourData &contour, bool isCounterClockwise);
    static double computeScale(const Polygon2D &input);
    static void flattenContours(const Polygon2D &input,
        java::ArrayList<_ContourData> &contours);
    static void classifyContourHierarchy(java::ArrayList<_ContourData> &contours);
    static int computeDepth(java::ArrayList<_ContourData> &contours,
        int contourIndex);
    static void normalizeOrientation(java::ArrayList<_IndexedVertex> &vertices,
        bool wantCounterClockwise);
};

#endif
