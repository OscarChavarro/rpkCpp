#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/planar/_PlanarPredicates.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/monotoneDecomposition/_Monotone.h"
/* Table to hold all the monotone polygons. Each monotone polygon is a */
/* circularly linked list */
java::ArrayList<_MonotoneChainNode> _Monotone::monotoneChainNodes;

/* chain init. information. This is used to decide which monotone polygon to */
/* split if there are several other polygons touching at the same vertex */
java::ArrayList<_VertexChain> _Monotone::vertexChains;

/* contains position of any vertex in the monotone chain for the polygon */
java::ArrayList<int> _Monotone::monotonePolygonEntryNode;

java::ArrayList<int> _Monotone::visitedTrapezoids;
java::ArrayList<int> _Monotone::reflexChain;

/* Trapezoids to be visited. Each one has PENDING_SIZE numbers: the monotone */
/* polygon, the trapezoid, the previous trapezoid and the direction. */
java::ArrayList<int> _Monotone::pendingTrapezoids;
static const int PENDING_SIZE = 4;

int _Monotone::nextChainNodeIndex;
int _Monotone::nextMonotonePolygonIndex;

/* A polygon with n vertices and h holes has n + 2*h - 2 triangles, so it has */
/* less than 2*n diagonals. Each diagonal adds one monotone polygon and two */
/* chain nodes. The vertices are numbered from 1. */
void _Monotone::prepareTables(int n) {
    long i;

    monotoneChainNodes.clear();
    monotoneChainNodes.ensureCapacity(5 * (long)n + 1);
    for (i = 0; i < 5 * (long)n + 1; i++) {
        monotoneChainNodes.add(_MonotoneChainNode());
    }

    vertexChains.clear();
    vertexChains.ensureCapacity((long)n + 1);
    reflexChain.clear();
    reflexChain.ensureCapacity((long)n + 1);
    for (i = 0; i < (long)n + 1; i++) {
        vertexChains.add(_VertexChain());
        reflexChain.add(0);
    }

    monotonePolygonEntryNode.clear();
    monotonePolygonEntryNode.ensureCapacity(2 * (long)n + 1);
    for (i = 0; i < 2 * (long)n + 1; i++) {
        monotonePolygonEntryNode.add(0);
    }

    pendingTrapezoids.clear();
    visitedTrapezoids.clear();
    visitedTrapezoids.ensureCapacity(_Construct::trapezoids.size());
    for (i = 0; i < _Construct::trapezoids.size(); i++) {
        visitedTrapezoids.add(0);
    }
}

int _Monotone::newMonotone(void)
/* return a new monotonePolygonEntryNode structure from the table */
{
    return ++nextMonotonePolygonIndex;
}

int _Monotone::newChainElement(void)
/* return a new chain element from the table */
{
    return ++nextChainNodeIndex;
}

/* Returns true if the edge from the base to a needs a smaller counterclockwise */
/* turn than the one to b, to reach the direction of the other point */
bool _Monotone::isCloserEdge(const Vector2Dd &base, const Vector2Dd &a,
                             const Vector2Dd &b, const Vector2Dd &other) {
    bool isSmallTurnA = _PlanarPredicates::orientation(base, a, other) >= 0;
    bool isSmallTurnB = _PlanarPredicates::orientation(base, b, other) >= 0;

    if (isSmallTurnA != isSmallTurnB)
        return isSmallTurnA;
    return _PlanarPredicates::orientation(base, b, a) > 0;
}

/* A vertex with diagonals belongs to several monotone polygons. Returns the */
/* slot of the edge of the vertex that starts the polygon where the diagonal */
/* to the other point is */
int _Monotone::findSlot(const _VertexChain &vertex, const Vector2Dd &other) {
    int slot = 0;

    for (int i = 1; i < vertex.adjacencySlotCount; i++) {
        if (isCloserEdge(vertex.point,
                         vertexChains.get(vertex.adjacentVertexIndices[i]).point,
                         vertexChains.get(vertex.adjacentVertexIndices[slot]).point, other))
            slot = i;
    }
    return slot;
}

int _Monotone::makeNewMonotonePolygon(int mcur, int v0, int v1)
/* v0 and v1 are specified in anti-clockwise order with respect to
 * the current monotone polygon mcur. Split the current polygon into
 * two polygons using the diagonal (v0, v1)
 */
{
    int p;
    int q;
    int ip;
    int iq;
    int mnew;
    int i;
    int j;
    int nf0;
    int nf1;
    _VertexChain *vp0, *vp1;

    if (v0 <= 0 || v1 <= 0) {
        return mcur;
    }

    vp0 = &vertexChains.get(v0);
    vp1 = &vertexChains.get(v1);

    if (vp0->adjacencySlotCount >= _VertexChain::SLOT_COUNT ||
        vp1->adjacencySlotCount >= _VertexChain::SLOT_COUNT ||
        nextMonotonePolygonIndex + 1 >= monotonePolygonEntryNode.size() ||
        nextChainNodeIndex + 2 >= monotoneChainNodes.size()) {
        _Construct::rejectContours();
    }

    mnew = newMonotone();

    ip = findSlot(*vp0, vp1->point);
    iq = findSlot(*vp1, vp0->point);

    p = vp0->chainNodeIndicesByAdjacency[ip];
    q = vp1->chainNodeIndicesByAdjacency[iq];

    /* At this stage, we have got the positions of v0 and v1 in the */
    /* desired chain. Now modify the linked lists */

    i = newChainElement(); /* for the new list */
    j = newChainElement();

    monotoneChainNodes.get(i).vertexIndex = v0;
    monotoneChainNodes.get(j).vertexIndex = v1;

    monotoneChainNodes.get(i).nextNodeIndex = monotoneChainNodes.get(p).nextNodeIndex;
    monotoneChainNodes.get(monotoneChainNodes.get(p).nextNodeIndex).previousNodeIndex = i;
    monotoneChainNodes.get(i).previousNodeIndex = j;
    monotoneChainNodes.get(j).nextNodeIndex = i;
    monotoneChainNodes.get(j).previousNodeIndex = monotoneChainNodes.get(q).previousNodeIndex;
    monotoneChainNodes.get(monotoneChainNodes.get(q).previousNodeIndex).nextNodeIndex = j;

    monotoneChainNodes.get(p).nextNodeIndex = q;
    monotoneChainNodes.get(q).previousNodeIndex = p;

    nf0 = vp0->adjacencySlotCount;
    nf1 = vp1->adjacencySlotCount;

    vp0->adjacentVertexIndices[ip] = v1;

    vp0->chainNodeIndicesByAdjacency[nf0] = i;
    vp0->adjacentVertexIndices[nf0] = monotoneChainNodes.get(monotoneChainNodes.get(i).nextNodeIndex).vertexIndex;
    vp1->chainNodeIndicesByAdjacency[nf1] = j;
    vp1->adjacentVertexIndices[nf1] = v0;

    vp0->adjacencySlotCount++;
    vp1->adjacencySlotCount++;

    monotonePolygonEntryNode.get(mcur) = p;
    monotonePolygonEntryNode.get(mnew) = i;
    return mnew;
}

/* Main routine to get monotone polygons from the trapezoidation of
 * the polygon.
 */
int _Monotone::monotonateTrapezoids(int n) {
    int i;
    int trapezoidStart;

    prepareTables(n);

    /* First locate a trapezoid which lies inside the polygon */
    /* and which is triangular */
    for (i = 0; i < _Construct::trapezoids.size(); i++) {
        if ( _Construct::trapezoids.get(i) && _Construct::trapezoids.get(i)->insidePolygon())
            break;
    }
    if (i == _Construct::trapezoids.size())
        return 0;
    trapezoidStart = i;

    /* Initialise the monotonePolygonEntryNode data-structure and start spanning all the */
    /* trapezoids within the polygon */

    for (i = 1; i <= n; i++) {
        monotoneChainNodes.get(i).previousNodeIndex = _Construct::segmentAt(i).previousSegmentIndex;
        monotoneChainNodes.get(i).nextNodeIndex = _Construct::segmentAt(i).nextSegmentIndex;
        monotoneChainNodes.get(i).vertexIndex = i;
        vertexChains.get(i).point = _Construct::segmentAt(i).startPoint;
        vertexChains.get(i).adjacentVertexIndices[0] = _Construct::segmentAt(i).nextSegmentIndex; /* nextNodeIndex vertex */
        vertexChains.get(i).chainNodeIndicesByAdjacency[0] = i;                       /* locn. of nextNodeIndex vertex */
        vertexChains.get(i).adjacencySlotCount = 1;
    }

    nextChainNodeIndex = n;
    nextMonotonePolygonIndex = 0;
    monotonePolygonEntryNode.get(0) = 1; /* position of any vertex in the first */
                /* chain  */

    /* traverse the polygon */
    if ( _Construct::trapezoidAt(trapezoidStart)->upperLeftTrapezoidIndex > 0) {
        traversePolygon(trapezoidStart, _Construct::trapezoidAt(trapezoidStart)->upperLeftTrapezoidIndex,
                        TR_FROM_UP);
    } else if ( _Construct::trapezoidAt(trapezoidStart)->lowerLeftTrapezoidIndex > 0) {
        traversePolygon(trapezoidStart, _Construct::trapezoidAt(trapezoidStart)->lowerLeftTrapezoidIndex,
                        TR_FROM_DN);
    }

    /* return the number of polygons created */
    return newMonotone();
}

/* Visits all the trapezoids of the polygon, in depth but without recursion: the */
/* ones that are added to the list by a trapezoid are visited in the same order, */
/* before the previous ones of the list */
void _Monotone::traversePolygon(int trnum, int from, int dir) {
    int next[PENDING_SIZE];
    long first;
    long last;
    int i;

    visitLater(0, trnum, from, dir);
    while (pendingTrapezoids.size() > 0) {
        first = pendingTrapezoids.size() - PENDING_SIZE;
        for (i = PENDING_SIZE - 1; i >= 0; i--) {
            next[i] = pendingTrapezoids.get(first + i);
            pendingTrapezoids.remove(first + i);
        }
        visitTrapezoid(next[0], next[1], next[2], next[3]);

        last = pendingTrapezoids.size() - PENDING_SIZE;
        for (; first < last; first += PENDING_SIZE, last -= PENDING_SIZE) {
            for (i = 0; i < PENDING_SIZE; i++) {
                int value = pendingTrapezoids.get(first + i);
                pendingTrapezoids.get(first + i) = pendingTrapezoids.get(last + i);
                pendingTrapezoids.get(last + i) = value;
            }
        }
    }
}

void _Monotone::visitLater(int mcur, int trnum, int from, int dir) {
    if (trnum > 0 && !visitedTrapezoids.get(trnum)) {
        pendingTrapezoids.add(mcur);
        pendingTrapezoids.add(trnum);
        pendingTrapezoids.add(from);
        pendingTrapezoids.add(dir);
    }
}

void _Monotone::visitTrapezoid(int mcur, int trnum, int from, int dir) {
    _TriangulationTrapezoid *trapezoid;
    int mnew;
    int v0;
    int v1;

    if (visitedTrapezoids.get(trnum))
        return;
    trapezoid = _Construct::trapezoidAt(trnum);

    visitedTrapezoids.get(trnum) = true;

    /* We have much more information available here. */
    /* rightSegmentIndex: goes upwards   */
    /* leftSegmentIndex: goes downwards */

    /* Initially assume that dir = TR_FROM_DN (from the leftChild) */
    /* Switch v0 and v1 if necessary afterwards */

    /* special cases for triangles with cusps at the opposite ends. */
    /* take care of this first */
    if ((trapezoid->upperLeftTrapezoidIndex <= 0) && (trapezoid->upperRightTrapezoidIndex <= 0)) {
        if ((trapezoid->lowerLeftTrapezoidIndex > 0) && (trapezoid->lowerRightTrapezoidIndex > 0)) {
            /* downward opening triangle */
            v0 = _Construct::trapezoidAt(trapezoid->lowerRightTrapezoidIndex)->leftSegmentIndex;
            v1 = trapezoid->leftSegmentIndex;
            if (from == trapezoid->lowerRightTrapezoidIndex) {
                mnew = makeNewMonotonePolygon(mcur, v1, v0);
                visitLater(mcur, trapezoid->lowerRightTrapezoidIndex, trnum, TR_FROM_UP);
                visitLater(mnew, trapezoid->lowerLeftTrapezoidIndex, trnum, TR_FROM_UP);
            } else {
                mnew = makeNewMonotonePolygon(mcur, v0, v1);
                visitLater(mcur, trapezoid->lowerLeftTrapezoidIndex, trnum, TR_FROM_UP);
                visitLater(mnew, trapezoid->lowerRightTrapezoidIndex, trnum, TR_FROM_UP);
            }
        } else {
            visitLater(mcur, trapezoid->upperLeftTrapezoidIndex, trnum, TR_FROM_DN);
            visitLater(mcur, trapezoid->upperRightTrapezoidIndex, trnum, TR_FROM_DN);
            visitLater(mcur, trapezoid->lowerLeftTrapezoidIndex, trnum, TR_FROM_UP);
            visitLater(mcur, trapezoid->lowerRightTrapezoidIndex, trnum, TR_FROM_UP);
        }
    } else if ((trapezoid->lowerLeftTrapezoidIndex <= 0) && (trapezoid->lowerRightTrapezoidIndex <= 0)) {
        if ((trapezoid->upperLeftTrapezoidIndex > 0) && (trapezoid->upperRightTrapezoidIndex > 0)) {
            /* upward opening triangle */
            v0 = trapezoid->rightSegmentIndex;
            v1 = _Construct::trapezoidAt(trapezoid->upperLeftTrapezoidIndex)->rightSegmentIndex;
            if (from == trapezoid->upperRightTrapezoidIndex) {
                mnew = makeNewMonotonePolygon(mcur, v1, v0);
                visitLater(mcur, trapezoid->upperRightTrapezoidIndex, trnum, TR_FROM_DN);
                visitLater(mnew, trapezoid->upperLeftTrapezoidIndex, trnum, TR_FROM_DN);
            } else {
                mnew = makeNewMonotonePolygon(mcur, v0, v1);
                visitLater(mcur, trapezoid->upperLeftTrapezoidIndex, trnum, TR_FROM_DN);
                visitLater(mnew, trapezoid->upperRightTrapezoidIndex, trnum, TR_FROM_DN);
            }
        } else {
            visitLater(mcur, trapezoid->upperLeftTrapezoidIndex, trnum, TR_FROM_DN);
            visitLater(mcur, trapezoid->upperRightTrapezoidIndex, trnum, TR_FROM_DN);
            visitLater(mcur, trapezoid->lowerLeftTrapezoidIndex, trnum, TR_FROM_UP);
            visitLater(mcur, trapezoid->lowerRightTrapezoidIndex, trnum, TR_FROM_UP);
        }
    } else if ((trapezoid->upperLeftTrapezoidIndex > 0) && (trapezoid->upperRightTrapezoidIndex > 0)) {
        if ((trapezoid->lowerLeftTrapezoidIndex > 0) && (trapezoid->lowerRightTrapezoidIndex > 0)) {
            /* downward + upward cusps */
            v0 = _Construct::trapezoidAt(trapezoid->lowerRightTrapezoidIndex)->leftSegmentIndex;
            v1 = _Construct::trapezoidAt(trapezoid->upperLeftTrapezoidIndex)->rightSegmentIndex;
            if (((dir == TR_FROM_DN) && (trapezoid->lowerRightTrapezoidIndex == from)) ||
                ((dir == TR_FROM_UP) && (trapezoid->upperRightTrapezoidIndex == from))) {
                mnew = makeNewMonotonePolygon(mcur, v1, v0);
                visitLater(mcur, trapezoid->upperRightTrapezoidIndex, trnum, TR_FROM_DN);
                visitLater(mcur, trapezoid->lowerRightTrapezoidIndex, trnum, TR_FROM_UP);
                visitLater(mnew, trapezoid->upperLeftTrapezoidIndex, trnum, TR_FROM_DN);
                visitLater(mnew, trapezoid->lowerLeftTrapezoidIndex, trnum, TR_FROM_UP);
            } else {
                mnew = makeNewMonotonePolygon(mcur, v0, v1);
                visitLater(mcur, trapezoid->upperLeftTrapezoidIndex, trnum, TR_FROM_DN);
                visitLater(mcur, trapezoid->lowerLeftTrapezoidIndex, trnum, TR_FROM_UP);
                visitLater(mnew, trapezoid->upperRightTrapezoidIndex, trnum, TR_FROM_DN);
                visitLater(mnew, trapezoid->lowerRightTrapezoidIndex, trnum, TR_FROM_UP);
            }
        } else { /* only downward cusp */
            if (_Construct::equalTo(&trapezoid->lowerPoint,
                                    &_Construct::segmentAt(trapezoid->leftSegmentIndex).endPoint)) {
                v0 = _Construct::trapezoidAt(trapezoid->upperLeftTrapezoidIndex)->rightSegmentIndex;
                v1 = _Construct::segmentAt(trapezoid->leftSegmentIndex).nextSegmentIndex;

                if ((dir == TR_FROM_UP) && (trapezoid->upperLeftTrapezoidIndex == from)) {
                    mnew = makeNewMonotonePolygon(mcur, v1, v0);
                    visitLater(mcur, trapezoid->upperLeftTrapezoidIndex, trnum, TR_FROM_DN);
                    visitLater(mnew, trapezoid->lowerLeftTrapezoidIndex, trnum, TR_FROM_UP);
                    visitLater(mnew, trapezoid->upperRightTrapezoidIndex, trnum, TR_FROM_DN);
                    visitLater(mnew, trapezoid->lowerRightTrapezoidIndex, trnum, TR_FROM_UP);
                } else {
                    mnew = makeNewMonotonePolygon(mcur, v0, v1);
                    visitLater(mcur, trapezoid->upperRightTrapezoidIndex, trnum, TR_FROM_DN);
                    visitLater(mcur, trapezoid->lowerLeftTrapezoidIndex, trnum, TR_FROM_UP);
                    visitLater(mcur, trapezoid->lowerRightTrapezoidIndex, trnum, TR_FROM_UP);
                    visitLater(mnew, trapezoid->upperLeftTrapezoidIndex, trnum, TR_FROM_DN);
                }
            } else {
                v0 = trapezoid->rightSegmentIndex;
                v1 = _Construct::trapezoidAt(trapezoid->upperLeftTrapezoidIndex)->rightSegmentIndex;
                if ((dir == TR_FROM_UP) && (trapezoid->upperRightTrapezoidIndex == from)) {
                    mnew = makeNewMonotonePolygon(mcur, v1, v0);
                    visitLater(mcur, trapezoid->upperRightTrapezoidIndex, trnum, TR_FROM_DN);
                    visitLater(mnew, trapezoid->lowerRightTrapezoidIndex, trnum, TR_FROM_UP);
                    visitLater(mnew, trapezoid->lowerLeftTrapezoidIndex, trnum, TR_FROM_UP);
                    visitLater(mnew, trapezoid->upperLeftTrapezoidIndex, trnum, TR_FROM_DN);
                } else {
                    mnew = makeNewMonotonePolygon(mcur, v0, v1);
                    visitLater(mcur, trapezoid->upperLeftTrapezoidIndex, trnum, TR_FROM_DN);
                    visitLater(mcur, trapezoid->lowerLeftTrapezoidIndex, trnum, TR_FROM_UP);
                    visitLater(mcur, trapezoid->lowerRightTrapezoidIndex, trnum, TR_FROM_UP);
                    visitLater(mnew, trapezoid->upperRightTrapezoidIndex, trnum, TR_FROM_DN);
                }
            }
        }
    } else if ((trapezoid->upperLeftTrapezoidIndex > 0) ||
               (trapezoid->upperRightTrapezoidIndex > 0)) /* no downward cusp */
    {
        if ((trapezoid->lowerLeftTrapezoidIndex > 0) && (trapezoid->lowerRightTrapezoidIndex > 0)) /* only upward cusp */
        {
            if (_Construct::equalTo(&trapezoid->upperPoint,
                                    &_Construct::segmentAt(trapezoid->leftSegmentIndex).startPoint)) {
                v0 = _Construct::trapezoidAt(trapezoid->lowerRightTrapezoidIndex)->leftSegmentIndex;
                v1 = trapezoid->leftSegmentIndex;
                if (!((dir == TR_FROM_DN) && (trapezoid->lowerLeftTrapezoidIndex == from))) {
                    mnew = makeNewMonotonePolygon(mcur, v1, v0);
                    visitLater(mcur, trapezoid->upperRightTrapezoidIndex, trnum, TR_FROM_DN);
                    visitLater(mcur, trapezoid->lowerRightTrapezoidIndex, trnum, TR_FROM_UP);
                    visitLater(mcur, trapezoid->upperLeftTrapezoidIndex, trnum, TR_FROM_DN);
                    visitLater(mnew, trapezoid->lowerLeftTrapezoidIndex, trnum, TR_FROM_UP);
                } else {
                    mnew = makeNewMonotonePolygon(mcur, v0, v1);
                    visitLater(mcur, trapezoid->lowerLeftTrapezoidIndex, trnum, TR_FROM_UP);
                    visitLater(mnew, trapezoid->upperLeftTrapezoidIndex, trnum, TR_FROM_DN);
                    visitLater(mnew, trapezoid->upperRightTrapezoidIndex, trnum, TR_FROM_DN);
                    visitLater(mnew, trapezoid->lowerRightTrapezoidIndex, trnum, TR_FROM_UP);
                }
            } else {
                v0 = _Construct::trapezoidAt(trapezoid->lowerRightTrapezoidIndex)->leftSegmentIndex;
                v1 = _Construct::segmentAt(trapezoid->rightSegmentIndex).nextSegmentIndex;

                if ((dir == TR_FROM_DN) && (trapezoid->lowerRightTrapezoidIndex == from)) {
                    mnew = makeNewMonotonePolygon(mcur, v1, v0);
                    visitLater(mcur, trapezoid->lowerRightTrapezoidIndex, trnum, TR_FROM_UP);
                    visitLater(mnew, trapezoid->upperRightTrapezoidIndex, trnum, TR_FROM_DN);
                    visitLater(mnew, trapezoid->upperLeftTrapezoidIndex, trnum, TR_FROM_DN);
                    visitLater(mnew, trapezoid->lowerLeftTrapezoidIndex, trnum, TR_FROM_UP);
                } else {
                    mnew = makeNewMonotonePolygon(mcur, v0, v1);
                    visitLater(mcur, trapezoid->upperLeftTrapezoidIndex, trnum, TR_FROM_DN);
                    visitLater(mcur, trapezoid->lowerLeftTrapezoidIndex, trnum, TR_FROM_UP);
                    visitLater(mcur, trapezoid->upperRightTrapezoidIndex, trnum, TR_FROM_DN);
                    visitLater(mnew, trapezoid->lowerRightTrapezoidIndex, trnum, TR_FROM_UP);
                }
            }
        } else /* no cusp */
        {
            if ( _Construct::equalTo(&trapezoid->upperPoint,
                                     &_Construct::segmentAt(trapezoid->leftSegmentIndex).startPoint) &&
                 _Construct::equalTo(&trapezoid->lowerPoint,
                                     &_Construct::segmentAt(trapezoid->rightSegmentIndex).startPoint)) {
                v0 = trapezoid->rightSegmentIndex;
                v1 = trapezoid->leftSegmentIndex;
                if (dir == TR_FROM_UP) {
                    mnew = makeNewMonotonePolygon(mcur, v1, v0);
                    visitLater(mcur, trapezoid->upperLeftTrapezoidIndex, trnum, TR_FROM_DN);
                    visitLater(mcur, trapezoid->upperRightTrapezoidIndex, trnum, TR_FROM_DN);
                    visitLater(mnew, trapezoid->lowerRightTrapezoidIndex, trnum, TR_FROM_UP);
                    visitLater(mnew, trapezoid->lowerLeftTrapezoidIndex, trnum, TR_FROM_UP);
                } else {
                    mnew = makeNewMonotonePolygon(mcur, v0, v1);
                    visitLater(mcur, trapezoid->lowerRightTrapezoidIndex, trnum, TR_FROM_UP);
                    visitLater(mcur, trapezoid->lowerLeftTrapezoidIndex, trnum, TR_FROM_UP);
                    visitLater(mnew, trapezoid->upperLeftTrapezoidIndex, trnum, TR_FROM_DN);
                    visitLater(mnew, trapezoid->upperRightTrapezoidIndex, trnum, TR_FROM_DN);
                }
            } else if ( _Construct::equalTo(
                           &trapezoid->upperPoint,
                           &_Construct::segmentAt(trapezoid->rightSegmentIndex).endPoint) &&
                        _Construct::equalTo(
                           &trapezoid->lowerPoint,
                           &_Construct::segmentAt(trapezoid->leftSegmentIndex).endPoint)) {
                v0 = _Construct::segmentAt(trapezoid->rightSegmentIndex).nextSegmentIndex;
                v1 = _Construct::segmentAt(trapezoid->leftSegmentIndex).nextSegmentIndex;

                if (dir == TR_FROM_UP) {
                    mnew = makeNewMonotonePolygon(mcur, v1, v0);
                    visitLater(mcur, trapezoid->upperLeftTrapezoidIndex, trnum, TR_FROM_DN);
                    visitLater(mcur, trapezoid->upperRightTrapezoidIndex, trnum, TR_FROM_DN);
                    visitLater(mnew, trapezoid->lowerRightTrapezoidIndex, trnum, TR_FROM_UP);
                    visitLater(mnew, trapezoid->lowerLeftTrapezoidIndex, trnum, TR_FROM_UP);
                } else {
                    mnew = makeNewMonotonePolygon(mcur, v0, v1);
                    visitLater(mcur, trapezoid->lowerRightTrapezoidIndex, trnum, TR_FROM_UP);
                    visitLater(mcur, trapezoid->lowerLeftTrapezoidIndex, trnum, TR_FROM_UP);
                    visitLater(mnew, trapezoid->upperLeftTrapezoidIndex, trnum, TR_FROM_DN);
                    visitLater(mnew, trapezoid->upperRightTrapezoidIndex, trnum, TR_FROM_DN);
                }
            } else /* no split possible */
            {
                visitLater(mcur, trapezoid->upperLeftTrapezoidIndex, trnum, TR_FROM_DN);
                visitLater(mcur, trapezoid->lowerLeftTrapezoidIndex, trnum, TR_FROM_UP);
                visitLater(mcur, trapezoid->upperRightTrapezoidIndex, trnum, TR_FROM_DN);
                visitLater(mcur, trapezoid->lowerRightTrapezoidIndex, trnum, TR_FROM_UP);
            }
        }
    }
}

/* For each monotone polygon, find the ymax and ymin (to determine the */
/* two y-monotone chains) and pass on this monotone polygon for greedy */
/* triangulation. */
/* Take care not to triangulate duplicate monotone polygons */
int _Monotone::triangulateMonotonePolygons(int numberOfVertices,
                                           int numberOfMonotonePolygons,
                                           java::ArrayList<Triangle> &op) {
    int i;
    Vector2Dd yMaxPoint;
    Vector2Dd yMinPoint;
    int p;
    int vfirst;
    int posmax;
    int v;
    int vcount;
    bool processed;

    op.clear();
    for (i = 0; i < numberOfMonotonePolygons; i++) {
        vcount = 1;
        processed = false;
        vfirst = monotoneChainNodes.get(monotonePolygonEntryNode.get(i)).vertexIndex;
        yMaxPoint = yMinPoint = vertexChains.get(vfirst).point;
        posmax = monotonePolygonEntryNode.get(i);
        monotoneChainNodes.get(monotonePolygonEntryNode.get(i)).isMarked = true;
        p = monotoneChainNodes.get(monotonePolygonEntryNode.get(i)).nextNodeIndex;
        while ((v = monotoneChainNodes.get(p).vertexIndex) != vfirst) {
            if (monotoneChainNodes.get(p).isMarked) {
                processed = true;
                break; /* break from while */
            } else
                monotoneChainNodes.get(p).isMarked = true;

            if (_Construct::greaterThan(&vertexChains.get(v).point, &yMaxPoint)) {
                yMaxPoint = vertexChains.get(v).point;
                posmax = p;
            }
            if (_Construct::lessThan(&vertexChains.get(v).point, &yMinPoint)) {
                yMinPoint = vertexChains.get(v).point;
            }
            p = monotoneChainNodes.get(p).nextNodeIndex;
            vcount++;
        }

        if (processed) /* Go to nextNodeIndex polygon */
            continue;

        if (vcount == 3) /* already a triangle */
        {
            addTriangle(numberOfVertices, monotoneChainNodes.get(p).vertexIndex,
                        monotoneChainNodes.get(monotoneChainNodes.get(p).nextNodeIndex).vertexIndex,
                        monotoneChainNodes.get(monotoneChainNodes.get(p).previousNodeIndex).vertexIndex, op);
        } else /* triangulate the polygon */
        {
            v = monotoneChainNodes.get(monotoneChainNodes.get(posmax).nextNodeIndex).vertexIndex;
            if (_Construct::equalTo(&vertexChains.get(v).point,
                                    &yMinPoint)) { /* LHS is a single line */
                triangulateSinglePolygon(numberOfVertices, posmax, TRI_LHS, op);
            } else
                triangulateSinglePolygon(numberOfVertices, posmax, TRI_RHS, op);
        }
    }

    return static_cast<int>(op.size());
}

void _Monotone::addTriangle(int numberOfVertices, int v0, int v1, int v2,
                            java::ArrayList<Triangle> &op) {
    if (op.size() >= 2 * (long)numberOfVertices) {
        _Construct::rejectContours();
    }
    Triangle triangle;
    triangle.add(v0);
    triangle.add(v1);
    triangle.add(v2);
    op.add(triangle);
}

/* A greedy corner-cutting algorithm to triangulate a y-monotone
 * polygon in O(n) time.
 * Joseph O-Rourke, Computational Geometry in C.
 */
int _Monotone::triangulateSinglePolygon(int nvert, int posmax, int side,
                                        java::ArrayList<Triangle> &op) {
    // Third stage: one of the two monotone chains of the polygon is a single edge,
    // so the convex corners of the other one are cut.
    int v;
    java::ArrayList<int> &rc = reflexChain;
    int ri = 0;
    int endv;
    int tmp;
    int chainNodeIndicesByAdjacency;

    if (side == TRI_RHS) /* RHS segment is a single segment */
    {
        rc.get(0) = monotoneChainNodes.get(posmax).vertexIndex;
        tmp = monotoneChainNodes.get(posmax).nextNodeIndex;
        rc.get(1) = monotoneChainNodes.get(tmp).vertexIndex;
        ri = 1;

        chainNodeIndicesByAdjacency = monotoneChainNodes.get(tmp).nextNodeIndex;
        v = monotoneChainNodes.get(chainNodeIndicesByAdjacency).vertexIndex;

        if ((endv = monotoneChainNodes.get(monotoneChainNodes.get(posmax).previousNodeIndex).vertexIndex) == 0)
            endv = nvert;
    } else /* LHS is a single segment */
    {
        tmp = monotoneChainNodes.get(posmax).nextNodeIndex;
        rc.get(0) = monotoneChainNodes.get(tmp).vertexIndex;
        tmp = monotoneChainNodes.get(tmp).nextNodeIndex;
        rc.get(1) = monotoneChainNodes.get(tmp).vertexIndex;
        ri = 1;

        chainNodeIndicesByAdjacency = monotoneChainNodes.get(tmp).nextNodeIndex;
        v = monotoneChainNodes.get(chainNodeIndicesByAdjacency).vertexIndex;

        endv = monotoneChainNodes.get(posmax).vertexIndex;
    }

    while ((v != endv) || (ri > 1)) {
        if (ri >= nvert) {
            _Construct::rejectContours();
        }
        if (ri > 0) /* reflex chain is non-empty */
        {
            if ( _PlanarPredicates::orientation(vertexChains.get(v).point, vertexChains.get(rc.get(ri - 1)).point, vertexChains.get(rc.get(ri)).point) > 0) { /* convex corner: cut if off */
                addTriangle(nvert, rc.get(ri - 1), rc.get(ri), v, op);
                ri--;
            } else /* non-convex */
            {      /* add v to the chain */
                ri++;
                rc.get(ri) = v;
                chainNodeIndicesByAdjacency = monotoneChainNodes.get(chainNodeIndicesByAdjacency).nextNodeIndex;
                v = monotoneChainNodes.get(chainNodeIndicesByAdjacency).vertexIndex;
            }
        } else /* reflex-chain empty: add v to the */
        {      /* reflex chain and advance it  */
            rc.get(++ri) = v;
            chainNodeIndicesByAdjacency = monotoneChainNodes.get(chainNodeIndicesByAdjacency).nextNodeIndex;
            v = monotoneChainNodes.get(chainNodeIndicesByAdjacency).vertexIndex;
        }
    } /* end-while */

    if (ri < 1) {
        _Construct::rejectContours();
    }

    /* reached the bottom vertex. Add in the triangle formed */
    addTriangle(nvert, rc.get(ri - 1), rc.get(ri), v, op);

    return 0;
}
