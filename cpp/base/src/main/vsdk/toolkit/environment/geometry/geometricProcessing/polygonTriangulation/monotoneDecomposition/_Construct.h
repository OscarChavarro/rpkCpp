#ifndef __CONSTRUCT__
#define __CONSTRUCT__

#include <cmath>
#include <cstdio>
#include <cstdlib>

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector2Dd.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/monotoneDecomposition/_TriangulationSegment.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/monotoneDecomposition/_TriangulationTrapezoid.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/monotoneDecomposition/_TriangulationTrapezoidQueryNode.h"
constexpr int T_X = 1;
constexpr int T_Y = 2;
constexpr int T_SINK = 3;

constexpr int SEGMENT_FIRST_ENDPOINT = 1;
constexpr int SEGMENT_LAST_ENDPOINT = 2;

constexpr int TRIANGULATION_INFINITY = 1 << 30;

constexpr int S_LEFT = 1;
constexpr int S_RIGHT = 2;

constexpr int ST_VALID = 1;
constexpr int ST_INVALID = 2;

/**
Trapezoidation T(S) of a set of segments and its query structure Q(S), built as
in the algorithm of [SEID1991].3.
*/
class _Construct {
  public:
    static int nextQueryNodeIndex;
    static int nextTrapezoidIndex;
    static java::ArrayList<_TriangulationTrapezoidQueryNode *> queryNodes;
    static java::ArrayList<_TriangulationTrapezoid *> trapezoids;
    static java::ArrayList<_TriangulationSegment> segments;
    static void resetTrapezoidQueryNodes();
    static void resetTrapezoids();
    static void prepareStorage(int nseg);

  private:
    static _TriangulationTrapezoidQueryNode *initQueryStructure(int segmentIndex);
    static int traceSegment(_TriangulationSegment *s, int trapezoidIndex);
    static void traceContours(int nseg);

  public:
    /**
    Order of the points of [SEID1991].2: by y, and from left to right for the same
    y. It is exact, so two different points never have the same height.
    */
    static bool greaterThan(Vector2Dd *firstPoint, Vector2Dd *secondPoint);
    static bool equalTo(Vector2Dd *firstPoint, Vector2Dd *secondPoint);
    static bool greaterThanEqualTo(Vector2Dd *firstPoint,
                                   Vector2Dd *secondPoint);
    static bool lessThan(Vector2Dd *firstPoint, Vector2Dd *secondPoint);

    /**
    Decision of the X nodes of [SEID1991].3.
    */
    static bool isLeftOf(int segmentIndex, Vector2Dd *point);

    /**
    @return true if the point is at the left of the line by the first two points,
    in any order, seen with the up direction up
    */
    static bool isLeftOf(Vector2Dd *a, Vector2Dd *b, Vector2Dd *point);

    /**
    Steps 2 to 4 of [SEID1991].3. The order of the segments, step 1, has to be
    ready in _RandomSegmentOrder.
    */
    static int constructTrapezoids(int nseg);
    static _TriangulationSegment &segmentAt(int index);
    /**
    Throws a VSDKFatalException if there is no such trapezoid, which only happens
    when the contours are not valid.
    */
    static _TriangulationTrapezoid *trapezoidAt(int index);
    static void rejectContours();
    static _TriangulationTrapezoidQueryNode *allocateQueryNode();
    static int allocateTrapezoidIndex();
};

#endif
