#include <cstdio>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/VSDKFatalException.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/planar/_PlanarPredicates.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/monotoneDecomposition/_Construct.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/monotoneDecomposition/_IncrementalSegmentInserter.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/monotoneDecomposition/_InsertionBatchSchedule.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/monotoneDecomposition/_RandomSegmentOrder.h"
java::ArrayList<_TriangulationTrapezoidQueryNode *> _Construct::queryNodes; /* Query structure */
java::ArrayList<_TriangulationTrapezoid *> _Construct::trapezoids;          /* Trapezoid structure */
java::ArrayList<_TriangulationSegment> _Construct::segments;             /* Segment table */

int _Construct::nextQueryNodeIndex;
int _Construct::nextTrapezoidIndex;

void _Construct::resetTrapezoidQueryNodes() {
    for (long i = 0; i < queryNodes.size(); i++) {
        delete queryNodes.get(i);
        queryNodes.get(i) = nullptr;
    }
    nextQueryNodeIndex = 1;
}

void _Construct::resetTrapezoids() {
    for (long i = 0; i < trapezoids.size(); i++) {
        delete trapezoids.get(i);
        trapezoids.get(i) = nullptr;
    }
    nextTrapezoidIndex = 1;
}

void _Construct::prepareStorage(int nseg) {
    // Keep 1-based indexing used by the original implementation.
    const int segCapacity = nseg + 1;
    const int trapCapacity = 16 * nseg + 16;
    const int queryCapacity = 32 * nseg + 32;

    // The ones of the previous polygon
    resetTrapezoids();
    resetTrapezoidQueryNodes();

    if (segments.size() != segCapacity) {
        segments.clear();
        segments.ensureCapacity(segCapacity);
        for (int i = 0; i < segCapacity; ++i) {
            segments.add(_TriangulationSegment());
        }
    }

    if (trapezoids.size() != trapCapacity) {
        trapezoids.clear();
        trapezoids.ensureCapacity(trapCapacity);
        for (int i = 0; i < trapCapacity; ++i) {
            trapezoids.add(nullptr);
        }
    }

    if (queryNodes.size() != queryCapacity) {
        queryNodes.clear();
        queryNodes.ensureCapacity(queryCapacity);
        for (int i = 0; i < queryCapacity; ++i) {
            queryNodes.add(nullptr);
        }
    }
}

bool _Construct::greaterThan(Vector2Dd *firstPoint, Vector2Dd *secondPoint) {
    return firstPoint->y > secondPoint->y ||
           (firstPoint->y == secondPoint->y && firstPoint->x > secondPoint->x);
}

bool _Construct::lessThan(Vector2Dd *firstPoint, Vector2Dd *secondPoint) {
    return greaterThan(secondPoint, firstPoint);
}

bool _Construct::greaterThanEqualTo(Vector2Dd *firstPoint,
                                    Vector2Dd *secondPoint) {
    return !greaterThan(secondPoint, firstPoint);
}

bool _Construct::equalTo(Vector2Dd *firstPoint, Vector2Dd *secondPoint) {
    return firstPoint->x == secondPoint->x && firstPoint->y == secondPoint->y;
}

bool _Construct::isLeftOf(int segmentIndex, Vector2Dd *point) {
    _TriangulationSegment *s = &segments.get(segmentIndex);
    return isLeftOf(&s->startPoint, &s->endPoint, point);
}

bool _Construct::isLeftOf(Vector2Dd *a, Vector2Dd *b, Vector2Dd *point) {
    if (greaterThan(b, a))
        return _PlanarPredicates::orientation(*a, *b, *point) > 0;
    return _PlanarPredicates::orientation(*b, *a, *point) > 0;
}

_TriangulationSegment &_Construct::segmentAt(int index) { return segments.get(index); }

_TriangulationTrapezoid *_Construct::trapezoidAt(int index) {
    if (index <= 0 || index >= trapezoids.size() || trapezoids.get(index) == nullptr) {
        rejectContours();
    }
    return trapezoids.get(index);
}

void _Construct::rejectContours() {
    throw VSDKFatalException("The polygon has contours that cross, overlap or touch");
}

_TriangulationTrapezoidQueryNode *_Construct::allocateQueryNode() {
    if (nextQueryNodeIndex < queryNodes.size()) {
        queryNodes.get(nextQueryNodeIndex) = new _TriangulationTrapezoidQueryNode();
        return queryNodes.get(nextQueryNodeIndex++);
    }
    fprintf(stderr, "new TrapezoidQueryNode: Query-table overflow\n");
    return nullptr;
}

int _Construct::allocateTrapezoidIndex() {
    if (nextTrapezoidIndex >= trapezoids.size()) {
        return -1;
    }
    return nextTrapezoidIndex++;
}

/* Initialise the query structure (Q) and the trapezoid table (T)
 * when the first segment is added to start the trapezoidation. The
 * query-tree starts out with 4 trapezoids, one S-node and 2 Y-nodes
 *
 *                4
 *   -----------------------------------
 *                \
 *      1          \        2
 *                  \
 *   -----------------------------------
 *                3
 */
_TriangulationTrapezoidQueryNode *_Construct::initQueryStructure(int segmentIndex) {
    // Step 2 of [SEID1991].3: T(S) and Q(S) for only one segment.
    _TriangulationTrapezoidQueryNode *i1;
    _TriangulationTrapezoidQueryNode *i2;
    _TriangulationTrapezoidQueryNode *i3;
    _TriangulationTrapezoidQueryNode *i4;
    _TriangulationTrapezoidQueryNode *i5;
    _TriangulationTrapezoidQueryNode *i6;
    _TriangulationTrapezoidQueryNode *i7;
    _TriangulationTrapezoidQueryNode *root;
    int t1;
    int t2;
    int t3;
    int t4;
    _TriangulationSegment *s = &segments.get(segmentIndex);

    nextQueryNodeIndex = 1;
    resetTrapezoids();
    resetTrapezoidQueryNodes();

    bool isUpward = greaterThan(&s->endPoint, &s->startPoint);
    i1 = allocateQueryNode();
    i1->queryNodeType = T_Y;
    i1->splitPoint = isUpward ? s->endPoint : s->startPoint; /* root */
    root = i1;

    i1->rightChild = i2 = allocateQueryNode();
    i2->queryNodeType = T_SINK;
    i2->parent = i1;

    i1->leftChild = i3 = allocateQueryNode();
    i3->queryNodeType = T_Y;
    i3->splitPoint = isUpward ? s->startPoint : s->endPoint;
    i3->parent = i1;

    i3->leftChild = i4 = allocateQueryNode();
    i4->queryNodeType = T_SINK;
    i4->parent = i3;

    i3->rightChild = i5 = allocateQueryNode();
    i5->queryNodeType = T_X;
    i5->segmentIndex = segmentIndex;
    i5->parent = i3;

    i5->leftChild = i6 = allocateQueryNode();
    i6->queryNodeType = T_SINK;
    i6->parent = i5;

    i5->rightChild = i7 = allocateQueryNode();
    i7->queryNodeType = T_SINK;
    i7->parent = i5;

    if (nextTrapezoidIndex >= trapezoids.size())
        return nullptr;
    t1 = nextTrapezoidIndex++; /* middle left */
    trapezoids.get(t1) = new _TriangulationTrapezoid();
    if (nextTrapezoidIndex >= trapezoids.size())
        return nullptr;
    t2 = nextTrapezoidIndex++; /* middle right */
    trapezoids.get(t2) = new _TriangulationTrapezoid();
    if (nextTrapezoidIndex >= trapezoids.size())
        return nullptr;
    t3 = nextTrapezoidIndex++; /* bottom-most */
    trapezoids.get(t3) = new _TriangulationTrapezoid();
    if (nextTrapezoidIndex >= trapezoids.size())
        return nullptr;
    t4 = nextTrapezoidIndex++; /* topmost */
    trapezoids.get(t4) = new _TriangulationTrapezoid();

    trapezoids.get(t1)->upperPoint = trapezoids.get(t2)->upperPoint = trapezoids.get(t4)->lowerPoint = i1->splitPoint;
    trapezoids.get(t1)->lowerPoint = trapezoids.get(t2)->lowerPoint = trapezoids.get(t3)->upperPoint = i3->splitPoint;
    trapezoids.get(t4)->upperPoint.y = (double)(TRIANGULATION_INFINITY);
    trapezoids.get(t4)->upperPoint.x = (double)(TRIANGULATION_INFINITY);
    trapezoids.get(t3)->lowerPoint.y = (double)-1 * (TRIANGULATION_INFINITY);
    trapezoids.get(t3)->lowerPoint.x = (double)-1 * (TRIANGULATION_INFINITY);
    trapezoids.get(t1)->rightSegmentIndex = trapezoids.get(t2)->leftSegmentIndex = segmentIndex;
    trapezoids.get(t1)->upperLeftTrapezoidIndex = trapezoids.get(t2)->upperLeftTrapezoidIndex = t4;
    trapezoids.get(t1)->lowerLeftTrapezoidIndex = trapezoids.get(t2)->lowerLeftTrapezoidIndex = t3;
    trapezoids.get(t4)->lowerLeftTrapezoidIndex = trapezoids.get(t3)->upperLeftTrapezoidIndex = t1;
    trapezoids.get(t4)->lowerRightTrapezoidIndex = trapezoids.get(t3)->upperRightTrapezoidIndex = t2;

    trapezoids.get(t1)->sinkNode = i6;
    trapezoids.get(t2)->sinkNode = i7;
    trapezoids.get(t3)->sinkNode = i4;
    trapezoids.get(t4)->sinkNode = i2;

    trapezoids.get(t1)->status = trapezoids.get(t2)->status = ST_VALID;
    trapezoids.get(t3)->status = trapezoids.get(t4)->status = ST_VALID;

    i2->trapezoidIndex = t4;
    i4->trapezoidIndex = t3;
    i6->trapezoidIndex = t1;
    i7->trapezoidIndex = t2;

    s->hasBeenInserted = true;
    return root;
}

/* Returns the trapezoid that contains the end of the segment, next to the */
/* segment. As the segment does not cross the ones of S, it only leaves each */
/* trapezoid through its lower side, or through its upper one if the segment */
/* goes up. */
int _Construct::traceSegment(_TriangulationSegment *s, int trapezoidIndex) {
    bool isUpward = greaterThan(&s->endPoint, &s->startPoint);
    int current = trapezoidIndex;

    for (long steps = 0; steps < trapezoids.size(); steps++) {
        _TriangulationTrapezoid *t = trapezoidAt(current);
        Vector2Dd *side = isUpward ? &t->upperPoint : &t->lowerPoint;
        bool isBeyond = isUpward ? greaterThan(&s->endPoint, side)
                                 : greaterThan(side, &s->endPoint);
        if (!isBeyond) {
            return current;
        }
        int left = isUpward ? t->upperLeftTrapezoidIndex : t->lowerLeftTrapezoidIndex;
        int right = isUpward ? t->upperRightTrapezoidIndex : t->lowerRightTrapezoidIndex;
        if (left > 0 && right > 0) {
            /* The two neighbours meet at the vertex of this side */
            current = isLeftOf(&s->startPoint, &s->endPoint, side) ? right : left;
        } else {
            current = (left > 0) ? left : right;
        }
    }
    rejectContours();
    return 0;
}

/* Step 3.2 of [SEID1991].3: traces the contours through T(S), to find the */
/* trapezoids of the endpoints of the segments that are not inserted yet. The */
/* query structure is only used where a trace starts: at a vertex of T(S), */
/* from the trapezoid that the previous trace found for it, or at the first */
/* vertex of a contour, as in the theorem 3. */
void _Construct::traceContours(int nseg) {
    int last;
    int first;
    int i;

    for (first = 1; first <= nseg; first = last + 1) {
        last = segments.get(first).previousSegmentIndex;
        int current = 0;
        for (i = first; i <= last; i++) {
            _TriangulationSegment *s = &segments.get(i);
            if (s->hasBeenInserted) {
                current = 0;
                continue;
            }
            if (current == 0) {
                current = s->startPointQueryNode->locateEndpoint(&s->startPoint, &s->endPoint);
            }
            s->startPointQueryNode = trapezoidAt(current)->sinkNode;
            current = traceSegment(s, current);
            s->endPointQueryNode = trapezoidAt(current)->sinkNode;
        }
    }
}

int _Construct::constructTrapezoids(int nseg) {
    int i;
    int h;
    int logStar;
    _TriangulationTrapezoidQueryNode *root;

    prepareStorage(nseg);

    root = initQueryStructure(_RandomSegmentOrder::chooseSegment());

    for (i = 1; i <= nseg; i++)
        segments.get(i).startPointQueryNode = segments.get(i).endPointQueryNode = root;

    /* Step 3 */
    logStar = _InsertionBatchSchedule::mathLogStarN(nseg);
    for (h = 1; h <= logStar; h++) {
        /* Step 3.1 */
        for (i = _InsertionBatchSchedule::mathN(nseg, h - 1) + 1;
             i <= _InsertionBatchSchedule::mathN(nseg, h); i++)
            _IncrementalSegmentInserter::addSegment(
                    _RandomSegmentOrder::chooseSegment());
        traceContours(nseg);
    }

    /* Step 4 */
    for (i = _InsertionBatchSchedule::mathN(nseg, logStar) + 1; i <= nseg; i++)
        _IncrementalSegmentInserter::addSegment(
                _RandomSegmentOrder::chooseSegment());

    return 0;
}
