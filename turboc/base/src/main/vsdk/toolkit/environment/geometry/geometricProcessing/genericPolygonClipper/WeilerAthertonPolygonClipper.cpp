#include <math.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/surface/polygon/_Polygon2DContour.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/genericPolygonClipper/WeilerAthertonPolygonClipper.h"

const double WeilerAthertonPolygonClipper::CONTACT_FRACTION = 0.0001;

WeilerAthertonPolygonClipper::WeilerAthertonPolygonClipper()
    : scale(0), contactDistance(0), originX(0), originY(0), clipPolyWA(0), subjectPolyWA(0), lastClipAbandoned(FALSE), inputEdgeCount(0)
{
}

WeilerAthertonPolygonClipper::~WeilerAthertonPolygonClipper()
{
    if ( clipPolyWA ) delete clipPolyWA;
    if ( subjectPolyWA ) delete subjectPolyWA;
}

void WeilerAthertonPolygonClipper::unionPolygons(Polygon2D* polygonARef, Polygon2D* polygonBRef, Polygon2D* unionPolyOutRef)
{
    if ( !polygonARef || !polygonBRef || !unionPolyOutRef ) return;
    buildArrangement(polygonBRef, polygonARef);
    walkContours(UNION, unionPolyOutRef, TRUE);
}

void WeilerAthertonPolygonClipper::clipPolygons(Polygon2D* clipPolyRef, Polygon2D* subjectPolyRef, Polygon2D* innerPolyOutRef, Polygon2D* outerPolyOutRef)
{
    if ( !innerPolyOutRef || !outerPolyOutRef || !clipPolyRef || !subjectPolyRef ) return;
    buildArrangement(clipPolyRef, subjectPolyRef);
    walkContours(INTERSECTION, innerPolyOutRef, FALSE);
    walkContours(DIFFERENCE, outerPolyOutRef, FALSE);
}

BOOLEAN WeilerAthertonPolygonClipper::isLastClipAbandoned() const
{
    return lastClipAbandoned;
}

_Polygon2DWA* WeilerAthertonPolygonClipper::getClipPolyWA() { return clipPolyWA; }
_Polygon2DWA* WeilerAthertonPolygonClipper::getSubjectPolyWA() { return subjectPolyWA; }

/**
Sets the scale (the diagonal of the combined bounding box of the operands)
and the origin of the cells of the nodes (its lower corner).
*/
void WeilerAthertonPolygonClipper::computeBounds(const Polygon2D& a, const Polygon2D& b)
{
    BOOLEAN found = FALSE;
    double minX = 0, minY = 0, maxX = 0, maxY = 0;
    /// BORROW: the two polygons of the caller; valid during the call.
    const Polygon2D* polygonsRef[2];
    polygonsRef[0] = &a;
    polygonsRef[1] = &b;
    for ( int p = 0; p < 2; ++p ) {
        for ( long i = 0; i < polygonsRef[p]->getLoops().size(); ++i ) {
            /// BORROW: element of a list; valid in this function; never deleted here.
            const _Polygon2DContour* loopRef = polygonsRef[p]->getLoops().get(i);
            for ( long j = 0; j < loopRef->getVertices().size(); ++j ) {
                const Vertex2D& v = loopRef->getVertices().get(j);
                if ( !found ) { minX = maxX = v.getX(); minY = maxY = v.getY(); found = TRUE; }
                else {
                    if ( v.getX() < minX ) minX = v.getX();
                    if ( v.getX() > maxX ) maxX = v.getX();
                    if ( v.getY() < minY ) minY = v.getY();
                    if ( v.getY() > maxY ) maxY = v.getY();
                }
            }
        }
    }
    scale = sqrt((maxX - minX)*(maxX - minX) + (maxY - minY)*(maxY - minY));
    originX = minX;
    originY = minY;
}

WeilerAthertonPolygonClipper::PairKey WeilerAthertonPolygonClipper::pairKey(long a, long b)
{
    return PairKey(a, b);
}

/** @param inside bits of the inside of the subject and of the clip */
BOOLEAN WeilerAthertonPolygonClipper::isInResult(int operation, int inside)
{
    const BOOLEAN subject = (inside & (1 << SUBJECT)) != 0;
    const BOOLEAN clip = (inside & (1 << CLIP)) != 0;
    switch ( operation ) {
      case INTERSECTION:
        return subject && clip;
      case DIFFERENCE:
        return subject && !clip;
      default:
        return subject || clip;
    }
}

void WeilerAthertonPolygonClipper::resetOutputPolygon(Polygon2D* polygonRef)
{
    for ( long int i = 0; i < polygonRef->getLoops().size(); ++i ) delete polygonRef->getLoops().get(i);
    polygonRef->getLoops().clear();
    polygonRef->nextLoop();
}

/**
Removes the element at a position of a list.

C++ port note: `list.remove(position)` is ambiguous with `remove(const T &)`
for the lists of `long` (see ArrayList.h): the pointer to the member chooses
`remove(long)`.
*/
void WeilerAthertonPolygonClipper::removeAt(ArrayList<long>& list, long position)
{
    void (ArrayList<long>::*removePosition)(long int) = &ArrayList<long>::remove;
    (list.*removePosition)(position);
}

//= Arrangement ===============================================================

void WeilerAthertonPolygonClipper::buildArrangement(const Polygon2D* clipPolyRef, const Polygon2D* subjectPolyRef)
{
    lastClipAbandoned = FALSE;
    nodeX.clear();
    nodeY.clear();
    nodeR.clear();
    nodeG.clear();
    nodeB.clear();
    nodeVertexOf.clear();
    nodeInsertions.clear();
    loopNodes.clear();
    loopInputEdges.clear();
    loopOperand.clear();
    inputEdgeCount = 0;
    insertedNodes.clear();
    crossedEdges.clear();

    nodeCells.clear();
    computeBounds(*clipPolyRef, *subjectPolyRef);
    contactDistance = CONTACT_FRACTION * scale;
    addOperand(subjectPolyRef, SUBJECT);
    addOperand(clipPolyRef, CLIP);
    while ( splitEdges() ) {
    }
    classifyGroups();
    buildPolygonsWA();
}

/**
Adds the contours of an operand, with their vertices merged in the nodes at
less than the contact distance. A contour that collapses to less than three
nodes is not added; any other one without area gives parts over the same
nodes an even number of times, which are not in the result.
*/
void WeilerAthertonPolygonClipper::addOperand(const Polygon2D* polygonRef, int operand)
{
    for ( long i = 0; i < polygonRef->getLoops().size(); i++ ) {
        /// BORROW: element of a list; valid in this function; never deleted here.
        const _Polygon2DContour* contourRef = polygonRef->getLoops().get(i);
        ArrayList<long> nodes;
        long j;
        for ( j = 0; j < contourRef->getVertices().size(); j++ ) {
            const Vertex2D& v = contourRef->getVertices().get(j);
            long node = nodeAt(v.getX(), v.getY(), -1);
            if ( node < 0 ) {
                node = addNode(v.getX(), v.getY(), v.getColor().r(), v.getColor().g(), v.getColor().b(), 0);
            }
            nodeVertexOf.set(node, nodeVertexOf.get(node) | (1 << operand));
            if ( nodes.size() == 0 || nodes.get(nodes.size() - 1) != node ) {
                nodes.add(node);
            }
        }
        removeRepeatedNodes(nodes);
        if ( nodes.size() < 3 ) {
            continue;
        }
        ArrayList<long> inputEdges;
        for ( j = 0; j < nodes.size(); j++ ) {
            // The ends of an input edge are in it already: a part of the edge
            // that ends near one of them does not take it again
            insertedNodes.put(pairKey(inputEdgeCount, nodes.get(j)), 1);
            insertedNodes.put(pairKey(inputEdgeCount, nodes.get((j + 1) % nodes.size())), 1);
            inputEdges.add(inputEdgeCount++);
        }
        loopNodes.add(nodes);
        loopInputEdges.add(inputEdges);
        loopOperand.add(operand);
    }
}

/**
@return the first node at less than the contact distance, or -1. The nodes
are kept in square cells as large as the contact distance, so the nodes to
test are in the cell of the point and in the eight around it.
@param excluded a node that is not returned, or -1
*/
long WeilerAthertonPolygonClipper::nodeAt(double x, double y, long excluded)
{
    if ( contactDistance <= 0 ) {
        return -1;
    }
    const double limit = contactDistance*contactDistance;
    const long column = cellCoordinate(x - originX);
    const long row = cellCoordinate(y - originY);
    long found = -1;
    for ( long i = column - 1; i <= column + 1; i++ ) {
        for ( long j = row - 1; j <= row + 1; j++ ) {
            /// BORROW: result of `HashMap::get`; valid in this function; never deleted here.
            const ArrayList<long>* cellRef = nodeCells.get(pairKey(i, j));
            if ( !cellRef ) continue;
            for ( long k = 0; k < cellRef->size(); k++ ) {
                const long node = cellRef->get(k);
                const double dx = nodeX.get(node) - x;
                const double dy = nodeY.get(node) - y;
                if ( node != excluded && dx*dx + dy*dy < limit && (found < 0 || node < found) ) {
                    found = node;
                }
            }
        }
    }
    return found;
}

/** @return the cell of a coordinate relative to the origin, from 1 */
long WeilerAthertonPolygonClipper::cellCoordinate(double offset)
{
    return (long)floor(offset/contactDistance) + 2;
}

WeilerAthertonPolygonClipper::PairKey WeilerAthertonPolygonClipper::cellKey(long node)
{
    return pairKey(cellCoordinate(nodeX.get(node) - originX), cellCoordinate(nodeY.get(node) - originY));
}

void WeilerAthertonPolygonClipper::addToCell(long node)
{
    if ( contactDistance <= 0 ) {
        return;
    }
    const PairKey key = cellKey(node);
    /// BORROW: result of `HashMap::get`; valid in this function; never deleted here.
    ArrayList<long>* cellRef = nodeCells.get(key);
    if ( cellRef ) {
        cellRef->add(node);
    }
    else {
        ArrayList<long> nodes;
        nodes.add(node);
        nodeCells.put(key, nodes);
    }
}

void WeilerAthertonPolygonClipper::removeFromCell(long node)
{
    if ( contactDistance <= 0 ) {
        return;
    }
    /// BORROW: result of `HashMap::get`; valid in this function; never deleted here.
    ArrayList<long>* cellRef = nodeCells.get(cellKey(node));
    removeAt(*cellRef, cellRef->indexOf(node));
}

long WeilerAthertonPolygonClipper::addNode(double x, double y, double r, double g, double b, int vertexOf)
{
    nodeX.add(x);
    nodeY.add(y);
    nodeR.add(r);
    nodeG.add(g);
    nodeB.add(b);
    nodeVertexOf.add(vertexOf);
    nodeInsertions.add(0);
    addToCell(nodeX.size() - 1);
    return nodeX.size() - 1;
}

/** Removes the repeated nodes and the spikes (a node between two equal ones) */
void WeilerAthertonPolygonClipper::removeRepeatedNodes(ArrayList<long>& nodes)
{
    BOOLEAN changed = TRUE;
    while ( changed ) {
        changed = FALSE;
        const long n = nodes.size();
        for ( long i = 0; i < n; i++ ) {
            const long next = (i + 1) % n;
            const long previous = (i + n - 1) % n;
            if ( n >= 2 && nodes.get(i) == nodes.get(next) ) {
                removeAt(nodes, next);
                changed = TRUE;
                break;
            }
            if ( n >= 3 && nodes.get(previous) == nodes.get(next) ) {
                if ( next > i ) {
                    removeAt(nodes, next);
                    removeAt(nodes, i);
                }
                else {
                    removeAt(nodes, i);
                    removeAt(nodes, next);
                }
                changed = TRUE;
                break;
            }
        }
    }
}

/** @return twice the signed area of a contour, positive if counterclockwise */
double WeilerAthertonPolygonClipper::loopArea(const ArrayList<long>& nodes)
{
    double area = 0;
    if ( nodes.size() == 0 ) {
        return 0;
    }
    const double x0 = nodeX.get(nodes.get(0));
    const double y0 = nodeY.get(nodes.get(0));
    for ( long i = 1; i + 1 < nodes.size(); i++ ) {
        const long a = nodes.get(i);
        const long b = nodes.get(i + 1);
        area += (nodeX.get(a) - x0)*(nodeY.get(b) - y0) - (nodeY.get(a) - y0)*(nodeX.get(b) - x0);
    }
    return area;
}

/**
One pass over the pairs of parts of edges of both operands, from different
input edges: a node of one part at less than the contact distance of the
other part is inserted in it, and two parts without contacts that cross get
a node in both.
@return true if something was inserted
*/
BOOLEAN WeilerAthertonPolygonClipper::splitEdges()
{
    insertionLoop.clear();
    insertionPosition.clear();
    insertionNode.clear();
    insertionParameter.clear();

    // The pairs of parts with overlapping boxes (grown by the contact
    // distance), by a sweep from the lowest x to the highest one
    ArrayList<long> partLoop;
    ArrayList<long> partPosition;
    ArrayList<double> minX;
    ArrayList<double> maxX;
    ArrayList<double> minY;
    ArrayList<double> maxY;
    for ( long a = 0; a < loopNodes.size(); a++ ) {
        const ArrayList<long>& nodes = loopNodes.get(a);
        for ( long i = 0; i < nodes.size(); i++ ) {
            const long n0 = nodes.get(i);
            const long n1 = nodes.get((i + 1) % nodes.size());
            partLoop.add(a);
            partPosition.add(i);
            minX.add(Math::min(nodeX.get(n0), nodeX.get(n1)) - contactDistance);
            maxX.add(Math::max(nodeX.get(n0), nodeX.get(n1)) + contactDistance);
            minY.add(Math::min(nodeY.get(n0), nodeY.get(n1)) - contactDistance);
            maxY.add(Math::max(nodeY.get(n0), nodeY.get(n1)) + contactDistance);
        }
    }
    ArrayList<long> order;
    sortByKey(order, minX);
    ArrayList<long> active;
    for ( long k = 0; k < order.size(); k++ ) {
        const long part = order.get(k);
        long kept = 0;
        for ( long m = 0; m < active.size(); m++ ) {
            const long other = active.get(m);
            if ( maxX.get(other) < minX.get(part) ) continue;
            active.set(kept++, other);
            if ( maxY.get(other) < minY.get(part) || minY.get(other) > maxY.get(part) ) continue;
            // The parts in the order of the contours, so the subject first
            if ( other < part ) {
                splitEdgePair(partLoop.get(other), partPosition.get(other), partLoop.get(part), partPosition.get(part));
            }
            else {
                splitEdgePair(partLoop.get(part), partPosition.get(part), partLoop.get(other), partPosition.get(other));
            }
        }
        while ( active.size() > kept ) {
            removeAt(active, active.size() - 1);
        }
        active.add(part);
    }
    if ( insertionNode.size() == 0 ) {
        return FALSE;
    }
    applyInsertions();
    return TRUE;
}

/**
Stable merge sort of the indices of the keys, by the keys.
@param order receives the indices
*/
void WeilerAthertonPolygonClipper::sortByKey(ArrayList<long>& order, const ArrayList<double>& keys)
{
    const long n = keys.size();
    ArrayList<long> scratch;
    long i;
    order.clear();
    for ( i = 0; i < n; i++ ) {
        order.add(i);
        scratch.add(i);
    }
    for ( long width = 1; width < n; width *= 2 ) {
        for ( long begin = 0; begin < n; begin += 2*width ) {
            const long middle = Math::min(begin + width, n);
            const long end = Math::min(begin + 2*width, n);
            long a = begin;
            long b = middle;
            for ( i = begin; i < end; i++ ) {
                if ( b == end || (a < middle && keys.get(order.get(a)) <= keys.get(order.get(b))) ) {
                    scratch.set(i, order.get(a++));
                }
                else {
                    scratch.set(i, order.get(b++));
                }
            }
        }
        for ( i = 0; i < n; i++ ) {
            order.set(i, scratch.get(i));
        }
    }
}

void WeilerAthertonPolygonClipper::splitEdgePair(long loopA, long positionA, long loopB, long positionB)
{
    if ( loopInputEdges.get(loopA).get(positionA) == loopInputEdges.get(loopB).get(positionB) ) {
        return;
    }
    const ArrayList<long>& nodesA = loopNodes.get(loopA);
    const ArrayList<long>& nodesB = loopNodes.get(loopB);
    const long a0 = nodesA.get(positionA);
    const long a1 = nodesA.get((positionA + 1) % nodesA.size());
    const long b0 = nodesB.get(positionB);
    const long b1 = nodesB.get((positionB + 1) % nodesB.size());
    const double margin = contactDistance;
    if ( Math::max(nodeX.get(b0), nodeX.get(b1)) < Math::min(nodeX.get(a0), nodeX.get(a1)) - margin ||
         Math::min(nodeX.get(b0), nodeX.get(b1)) > Math::max(nodeX.get(a0), nodeX.get(a1)) + margin ||
         Math::max(nodeY.get(b0), nodeY.get(b1)) < Math::min(nodeY.get(a0), nodeY.get(a1)) - margin ||
         Math::min(nodeY.get(b0), nodeY.get(b1)) > Math::max(nodeY.get(a0), nodeY.get(a1)) + margin ) {
        return;
    }
    BOOLEAN contact = FALSE;
    if ( scheduleContact(b0, loopA, positionA, a0, a1) ) contact = TRUE;
    if ( scheduleContact(b1, loopA, positionA, a0, a1) ) contact = TRUE;
    if ( scheduleContact(a0, loopB, positionB, b0, b1) ) contact = TRUE;
    if ( scheduleContact(a1, loopB, positionB, b0, b1) ) contact = TRUE;
    if ( !contact && a0 != b0 && a0 != b1 && a1 != b0 && a1 != b1 ) {
        scheduleCrossing(loopA, positionA, loopB, positionB);
    }
}

/**
Inserts a node in the part of an edge from `from` to `to`, at the position
`position` of a contour, if the node is at less than the contact distance of
the part and is not one of its ends.
@return true if the node is at less than the contact distance of the part
*/
BOOLEAN WeilerAthertonPolygonClipper::scheduleContact(long node, long loop, long position, long from, long to)
{
    if ( node == from || node == to ) {
        return FALSE;
    }
    if ( distanceSquaredToSegment(nodeX.get(node), nodeY.get(node), from, to) >= contactDistance*contactDistance ) {
        return FALSE;
    }
    scheduleInsertion(loop, position, node);
    return TRUE;
}

/**
Inserts a node in both parts of edges if they cross. The color of a new node
comes from the first part, which is the one of the subject if only one of
them is.
*/
void WeilerAthertonPolygonClipper::scheduleCrossing(long loopS, long positionS, long loopC, long positionC)
{
    const ArrayList<long>& nodesS = loopNodes.get(loopS);
    const ArrayList<long>& nodesC = loopNodes.get(loopC);
    const long s0 = nodesS.get(positionS);
    const long s1 = nodesS.get((positionS + 1) % nodesS.size());
    const long c0 = nodesC.get(positionC);
    const long c1 = nodesC.get((positionC + 1) % nodesC.size());
    const long edgeS = loopInputEdges.get(loopS).get(positionS);
    const long edgeC = loopInputEdges.get(loopC).get(positionC);
    const double side0 = orientation(c0, c1, s0);
    const double side1 = orientation(c0, c1, s1);
    const double side2 = orientation(s0, s1, c0);
    const double side3 = orientation(s0, s1, c1);
    if ( !((side0 < 0 && side1 > 0) || (side0 > 0 && side1 < 0)) ||
         !((side2 < 0 && side3 > 0) || (side2 > 0 && side3 < 0)) ) {
        return;
    }
    const PairKey key = edgeS < edgeC ? pairKey(edgeS, edgeC) : pairKey(edgeC, edgeS);
    if ( crossedEdges.containsKey(key) ) {
        return;
    }
    crossedEdges.put(key, 1);
    const double t = side0 / (side0 - side1);
    const double x = nodeX.get(s0) + t*(nodeX.get(s1) - nodeX.get(s0));
    const double y = nodeY.get(s0) + t*(nodeY.get(s1) - nodeY.get(s0));
    long node = nodeAt(x, y, -1);
    if ( node < 0 ) {
        node = addNode(x, y,
            nodeR.get(s0) + t*(nodeR.get(s1) - nodeR.get(s0)),
            nodeG.get(s0) + t*(nodeG.get(s1) - nodeG.get(s0)),
            nodeB.get(s0) + t*(nodeB.get(s1) - nodeB.get(s0)), 0);
    }
    if ( node != s0 && node != s1 ) {
        scheduleInsertion(loopS, positionS, node);
    }
    if ( node != c0 && node != c1 ) {
        scheduleInsertion(loopC, positionC, node);
    }
}

/** Schedules the insertion of a node, if its input edge does not have it yet */
void WeilerAthertonPolygonClipper::scheduleInsertion(long loop, long position, long node)
{
    const PairKey key = pairKey(loopInputEdges.get(loop).get(position), node);
    if ( insertedNodes.containsKey(key) ) {
        return;
    }
    insertedNodes.put(key, 1);
    const ArrayList<long>& nodes = loopNodes.get(loop);
    const long from = nodes.get(position);
    const long to = nodes.get((position + 1) % nodes.size());
    const double dx = nodeX.get(to) - nodeX.get(from);
    const double dy = nodeY.get(to) - nodeY.get(from);
    const double length2 = dx*dx + dy*dy;
    double t = 0;
    if ( length2 > 0 ) {
        t = ((nodeX.get(node) - nodeX.get(from))*dx + (nodeY.get(node) - nodeY.get(from))*dy) / length2;
    }
    insertionLoop.add(loop);
    insertionPosition.add(position);
    insertionNode.add(node);
    insertionParameter.add(t);
}

/**
Inserts the scheduled nodes. In each contour they go from the last position to
the first one, and in each part from the last parameter to the first one, so
that the positions do not change before their insertion.

A vertex of the clip (only), inserted for the first time and in only one
edge, of the subject, moves to its closest point on that edge, unless another
node is at less than the contact distance of that point: the nodes stay
apart, as an edge that ends near a node would take it again and fold back.
*/
void WeilerAthertonPolygonClipper::applyInsertions()
{
    ArrayList<long> pass;
    long i;
    for ( i = 0; i < nodeX.size(); i++ ) {
        pass.add(0);
    }
    for ( i = 0; i < insertionNode.size(); i++ ) {
        pass.set(insertionNode.get(i), pass.get(insertionNode.get(i)) + 1);
    }
    for ( i = 0; i < insertionNode.size(); i++ ) {
        const long node = insertionNode.get(i);
        const long loop = insertionLoop.get(i);
        if ( loopOperand.get(loop) == SUBJECT && nodeVertexOf.get(node) == (1 << CLIP) &&
             nodeInsertions.get(node) == 0 && pass.get(node) == 1 ) {
            const ArrayList<long>& nodes = loopNodes.get(loop);
            const long from = nodes.get(insertionPosition.get(i));
            const long to = nodes.get((insertionPosition.get(i) + 1) % nodes.size());
            double t = insertionParameter.get(i);
            if ( t < 0 ) t = 0;
            if ( t > 1 ) t = 1;
            const double x = nodeX.get(from) + t*(nodeX.get(to) - nodeX.get(from));
            const double y = nodeY.get(from) + t*(nodeY.get(to) - nodeY.get(from));
            if ( nodeAt(x, y, node) < 0 ) {
                removeFromCell(node);
                nodeX.set(node, x);
                nodeY.set(node, y);
                addToCell(node);
            }
        }
    }
    for ( i = 0; i < nodeX.size(); i++ ) {
        nodeInsertions.set(i, nodeInsertions.get(i) + pass.get(i));
    }
    ArrayList<long> order;
    ArrayList<long> scratch;
    for ( i = 0; i < insertionNode.size(); i++ ) {
        order.add(i);
        scratch.add(i);
    }
    sortInsertions(order, scratch, 0, order.size());
    for ( long k = 0; k < order.size(); k++ ) {
        const long insertion = order.get(k);
        const long loop = insertionLoop.get(insertion);
        const long position = insertionPosition.get(insertion);
        ArrayList<long>& nodes = loopNodes.get(loop);
        ArrayList<long>& inputEdges = loopInputEdges.get(loop);
        nodes.add(position + 1, insertionNode.get(insertion));
        inputEdges.add(position + 1, inputEdges.get(position));
    }
}

BOOLEAN WeilerAthertonPolygonClipper::isInsertionBefore(long a, long b)
{
    if ( insertionLoop.get(a) != insertionLoop.get(b) ) {
        return insertionLoop.get(a) < insertionLoop.get(b);
    }
    if ( insertionPosition.get(a) != insertionPosition.get(b) ) {
        return insertionPosition.get(a) > insertionPosition.get(b);
    }
    return insertionParameter.get(a) > insertionParameter.get(b);
}

/** Stable merge sort of the insertions, by `isInsertionBefore` */
void WeilerAthertonPolygonClipper::sortInsertions(ArrayList<long>& order, ArrayList<long>& scratch, long begin, long end)
{
    if ( end - begin < 2 ) {
        return;
    }
    const long middle = begin + (end - begin)/2;
    sortInsertions(order, scratch, begin, middle);
    sortInsertions(order, scratch, middle, end);
    long a = begin;
    long b = middle;
    long i;
    for ( i = begin; i < end; i++ ) {
        if ( b == end || (a < middle && !isInsertionBefore(order.get(b), order.get(a))) ) {
            scratch.set(i, order.get(a++));
        }
        else {
            scratch.set(i, order.get(b++));
        }
    }
    for ( i = begin; i < end; i++ ) {
        order.set(i, scratch.get(i));
    }
}

//= Classification ============================================================

/**
Groups the parts of the edges by their ends, and finds the inside of both
operands at each side of each group. The ray of the test goes from the middle
of the group along the axis closest to its normal, and does not cross the
parts of the group: the inside at the other side of the group changes if they
are an odd number. The middle is not over another part, which would cross
the group or be in it.
*/
void WeilerAthertonPolygonClipper::classifyGroups()
{
    groupFrom.clear();
    groupTo.clear();
    groupLeft.clear();
    groupRight.clear();
    groupInputEdge.clear();
    HashMap<PairKey, long> groupOf;
    ArrayList<long> counts[2];
    ArrayList<long> partFrom;
    ArrayList<long> partTo;
    ArrayList<int> partOperand;
    ArrayList<long> partGroup;
    for ( long i = 0; i < loopNodes.size(); i++ ) {
        const ArrayList<long>& nodes = loopNodes.get(i);
        const int operand = loopOperand.get(i);
        for ( long j = 0; j < nodes.size(); j++ ) {
            const long a = nodes.get(j);
            const long b = nodes.get((j + 1) % nodes.size());
            if ( a == b ) continue;
            const long low = a < b ? a : b;
            const long high = a < b ? b : a;
            const PairKey key = pairKey(low, high);
            /// BORROW: result of `HashMap::get`; valid in this function; never deleted here.
            const long* foundRef = groupOf.get(key);
            long group;
            if ( foundRef ) {
                group = *foundRef;
            }
            else {
                group = groupFrom.size();
                groupOf.put(key, group);
                groupFrom.add(low);
                groupTo.add(high);
                groupLeft.add(0);
                groupRight.add(0);
                groupInputEdge.add(loopInputEdges.get(i).get(j));
                counts[SUBJECT].add(0);
                counts[CLIP].add(0);
            }
            counts[operand].set(group, counts[operand].get(group) + 1);
            partFrom.add(a);
            partTo.add(b);
            partOperand.add(operand);
            partGroup.add(group);
        }
    }

    // The parts by rows (for the rays to +x) and by columns (to +y): a ray
    // only needs the parts of its row or column, each one there once
    ArrayList<double> partMinX;
    ArrayList<double> partMaxX;
    ArrayList<double> partMinY;
    ArrayList<double> partMaxY;
    for ( long p = 0; p < partFrom.size(); p++ ) {
        const long a = partFrom.get(p);
        const long b = partTo.get(p);
        partMinX.add(Math::min(nodeX.get(a), nodeX.get(b)));
        partMaxX.add(Math::max(nodeX.get(a), nodeX.get(b)));
        partMinY.add(Math::min(nodeY.get(a), nodeY.get(b)));
        partMaxY.add(Math::max(nodeY.get(a), nodeY.get(b)));
    }
    const long buckets = 2*(long)ceil(sqrt((double)partFrom.size())) + 1;
    ArrayList<long> rowStart;
    ArrayList<long> rowParts;
    ArrayList<long> columnStart;
    ArrayList<long> columnParts;
    double rowOrigin;
    double rowHeight;
    double columnOrigin;
    double columnWidth;
    bucketParts(partMinY, partMaxY, buckets, rowStart, rowParts, &rowOrigin, &rowHeight);
    bucketParts(partMinX, partMaxX, buckets, columnStart, columnParts, &columnOrigin, &columnWidth);

    for ( long g = 0; g < groupFrom.size(); g++ ) {
        const long low = groupFrom.get(g);
        const long high = groupTo.get(g);
        const double dx = nodeX.get(high) - nodeX.get(low);
        const double dy = nodeY.get(high) - nodeY.get(low);
        if ( dx == 0 && dy == 0 ) continue;
        const double x = (nodeX.get(low) + nodeX.get(high))/2;
        const double y = (nodeY.get(low) + nodeY.get(high))/2;
        // A ray to +x for a part closer to the vertical, else to +y
        const BOOLEAN alongX = fabs(dy) >= fabs(dx);
        const BOOLEAN rayAtRight = alongX ? dy > 0 : dx < 0;
        BOOLEAN inside[2];
        inside[0] = FALSE;
        inside[1] = FALSE;
        const long bucket = alongX ? bucketOf(y, rowOrigin, rowHeight, buckets) :
            bucketOf(x, columnOrigin, columnWidth, buckets);
        /// BORROW: `columnStart`, `rowStart`; valid in this function; never deleted here.
        const ArrayList<long>* startRef = alongX ? &rowStart : &columnStart;
        /// BORROW: `columnParts`, `rowParts`; valid in this function; never deleted here.
        const ArrayList<long>* partsRef = alongX ? &rowParts : &columnParts;
        for ( long k = startRef->get(bucket); k < startRef->get(bucket + 1); k++ ) {
            const long p = partsRef->get(k);
            if ( partGroup.get(p) == g ) continue;
            const long a = partFrom.get(p);
            const long b = partTo.get(p);
            const double ax = nodeX.get(a);
            const double ay = nodeY.get(a);
            const double bx = nodeX.get(b);
            const double by = nodeY.get(b);
            BOOLEAN crosses;
            if ( alongX ) {
                crosses = (ay > y) != (by > y) && x < ax + (y - ay)*(bx - ax)/(by - ay);
            }
            else {
                crosses = (ax > x) != (bx > x) && y < ay + (x - ax)*(by - ay)/(bx - ax);
            }
            if ( crosses ) {
                inside[partOperand.get(p)] = !inside[partOperand.get(p)];
            }
        }
        int left = 0;
        int right = 0;
        for ( int operand = 0; operand < 2; operand++ ) {
            const BOOLEAN rayside = inside[operand];
            BOOLEAN other = rayside;
            if ( counts[operand].get(g) % 2 != 0 ) other = !rayside;
            const BOOLEAN atRight = rayAtRight ? rayside : other;
            const BOOLEAN atLeft = rayAtRight ? other : rayside;
            if ( atRight ) right |= 1 << operand;
            if ( atLeft ) left |= 1 << operand;
        }
        groupLeft.set(g, left);
        groupRight.set(g, right);
    }
}

/**
Distributes the parts in buckets of equal size along one axis: each part goes
to the buckets of its interval.
@param start receives, for each bucket, its first position in `parts`, and
the end of the last one
*/
void WeilerAthertonPolygonClipper::bucketParts(const ArrayList<double>& low, const ArrayList<double>& high,
    long buckets, ArrayList<long>& start, ArrayList<long>& parts, double* originRef, double* sizeRef)
{
    double minimum = 0;
    double maximum = 0;
    long p;
    long b;
    for ( p = 0; p < low.size(); p++ ) {
        if ( p == 0 || low.get(p) < minimum ) minimum = low.get(p);
        if ( p == 0 || high.get(p) > maximum ) maximum = high.get(p);
    }
    *originRef = minimum;
    *sizeRef = (maximum - minimum)/buckets;
    start.clear();
    parts.clear();
    for ( b = 0; b <= buckets; b++ ) {
        start.add(0);
    }
    for ( p = 0; p < low.size(); p++ ) {
        const long last = bucketOf(high.get(p), *originRef, *sizeRef, buckets);
        for ( b = bucketOf(low.get(p), *originRef, *sizeRef, buckets); b <= last; b++ ) {
            start.set(b + 1, start.get(b + 1) + 1);
        }
    }
    for ( b = 0; b < buckets; b++ ) {
        start.set(b + 1, start.get(b + 1) + start.get(b));
    }
    ArrayList<long> next;
    for ( b = 0; b <= buckets; b++ ) {
        next.add(start.get(b));
    }
    for ( long k = 0; k < start.get(buckets); k++ ) {
        parts.add(0);
    }
    for ( p = 0; p < low.size(); p++ ) {
        const long last = bucketOf(high.get(p), *originRef, *sizeRef, buckets);
        for ( b = bucketOf(low.get(p), *originRef, *sizeRef, buckets); b <= last; b++ ) {
            parts.set(next.get(b), p);
            next.set(b, next.get(b) + 1);
        }
    }
}

/**
@return the bucket of a coordinate, which does not decrease with it, so the
bucket of a point between the ends of a part is between theirs
*/
long WeilerAthertonPolygonClipper::bucketOf(double value, double origin, double size, long buckets)
{
    if ( !(size > 0) ) {
        return 0;
    }
    const double position = floor((value - origin)/size);
    if ( position < 0 ) return 0;
    if ( position > buckets - 1 ) return buckets - 1;
    return (long)position;
}

/** Builds the contours of `getClipPolyWA` and `getSubjectPolyWA` */
void WeilerAthertonPolygonClipper::buildPolygonsWA()
{
    if ( clipPolyWA ) { delete clipPolyWA; clipPolyWA = 0; }
    if ( subjectPolyWA ) { delete subjectPolyWA; subjectPolyWA = 0; }
    ArrayList<int> usedBy;
    ArrayList<_DoubleLinkedListNode<_VertexNode2D>*> subjectNodes;
    ArrayList<_DoubleLinkedListNode<_VertexNode2D>*> clipNodes;
    long i;
    for ( i = 0; i < nodeX.size(); i++ ) {
        usedBy.add(0);
        subjectNodes.add(0);
        clipNodes.add(0);
    }
    for ( i = 0; i < loopNodes.size(); i++ ) {
        const ArrayList<long>& nodes = loopNodes.get(i);
        for ( long j = 0; j < nodes.size(); j++ ) {
            usedBy.set(nodes.get(j), usedBy.get(nodes.get(j)) | (1 << loopOperand.get(i)));
        }
    }
    subjectPolyWA = buildPolygonWA(SUBJECT, usedBy, subjectNodes);
    clipPolyWA = buildPolygonWA(CLIP, usedBy, clipNodes);
    for ( i = 0; i < nodeX.size(); i++ ) {
        if ( subjectNodes.get(i) && clipNodes.get(i) ) {
            subjectNodes.get(i)->getData().setPairNode(clipNodes.get(i));
            clipNodes.get(i)->getData().setPairNode(subjectNodes.get(i));
        }
    }
}

_Polygon2DWA* WeilerAthertonPolygonClipper::buildPolygonWA(int operand, const ArrayList<int>& usedBy,
    ArrayList<_DoubleLinkedListNode<_VertexNode2D>*>& firstNodes)
{
    /// OWN: returned to the caller.
    _Polygon2DWA* polygon = new _Polygon2DWA();
    BOOLEAN first = TRUE;
    for ( long i = 0; i < loopNodes.size(); i++ ) {
        if ( loopOperand.get(i) != operand ) continue;
        if ( !first ) polygon->nextLoop();
        first = FALSE;
        /// BORROW: element of a list; valid in this function; never deleted here.
        _Polygon2DContourWA* contourRef = polygon->getLoops().get(polygon->getLoops().size() - 1);
        const ArrayList<long>& nodes = loopNodes.get(i);
        long j;
        for ( j = 0; j < nodes.size(); j++ ) {
            const long node = nodes.get(j);
            contourRef->addVertex(nodeX.get(node), nodeY.get(node), nodeR.get(node), nodeG.get(node), nodeB.get(node));
        }
        contourRef->setHole(loopArea(nodes) < 0);
        /// BORROW: result of `_CircularDoubleLinkedList::getHead`, result of
        /// `_DoubleLinkedListNode::getNext`; valid in this function; never deleted here.
        _DoubleLinkedListNode<_VertexNode2D>* listNodeRef = contourRef->getVertices().getHead();
        for ( j = 0; j < nodes.size(); j++ ) {
            const long node = nodes.get(j);
            if ( (nodeVertexOf.get(node) & (1 << operand)) == 0 ) {
                listNodeRef->getData().setFlags(INSERTED_CUT);
            }
            if ( usedBy.get(node) == 3 ) {
                contourRef->setClipped(TRUE);
            }
            if ( firstNodes.get(node) == 0 ) {
                firstNodes.set(node, listNodeRef);
            }
            listNodeRef = listNodeRef->getNext();
        }
    }
    return polygon;
}

//= Walk ======================================================================

/**
Walks the parts of the result of an operation into the contours of `outputRef`.
@param simplify true to remove the nodes between two collinear parts
*/
void WeilerAthertonPolygonClipper::walkContours(int operation, Polygon2D* outputRef, BOOLEAN simplify)
{
    // The groups with the result at one side, with the result at their left
    ArrayList<long> from;
    ArrayList<long> to;
    ArrayList<long> inputEdge;
    for ( long g = 0; g < groupFrom.size(); g++ ) {
        const BOOLEAN left = isInResult(operation, groupLeft.get(g));
        const BOOLEAN right = isInResult(operation, groupRight.get(g));
        if ( left && !right ) {
            from.add(groupFrom.get(g));
            to.add(groupTo.get(g));
            inputEdge.add(groupInputEdge.get(g));
        }
        else if ( right && !left ) {
            from.add(groupTo.get(g));
            to.add(groupFrom.get(g));
            inputEdge.add(groupInputEdge.get(g));
        }
    }
    resetOutputPolygon(outputRef);

    // Outgoing parts of each node, in their order
    ArrayList<long> firstOut;
    ArrayList<long> nextOut;
    ArrayList<int> used;
    ArrayList<long> outDegree;
    long i;
    for ( i = 0; i < nodeX.size(); i++ ) {
        firstOut.add(-1);
        outDegree.add(0);
    }
    for ( i = 0; i < from.size(); i++ ) {
        nextOut.add(-1);
        used.add(0);
    }
    for ( i = from.size() - 1; i >= 0; i-- ) {
        nextOut.set(i, firstOut.get(from.get(i)));
        firstOut.set(from.get(i), i);
        outDegree.set(from.get(i), outDegree.get(from.get(i)) + 1);
    }

    BOOLEAN emptyOutput = TRUE;
    for ( long start = 0; start < from.size(); start++ ) {
        if ( used.get(start) ) continue;
        // The nodes, and the input edge of the part going out of each one
        ArrayList<long> contour;
        ArrayList<long> contourEdges;
        BOOLEAN closed = FALSE;
        long current = start;
        used.set(start, 1);
        contour.add(from.get(start));
        contourEdges.add(inputEdge.get(start));
        while ( TRUE ) {
            const long node = to.get(current);
            const long next = nextEdge(current, TRUE, from, to, firstOut, nextOut, used);
            if ( node == from.get(start) &&
                 (next < 0 || nextEdge(current, FALSE, from, to, firstOut, nextOut, used) == start) ) {
                closed = TRUE;
                break;
            }
            if ( next < 0 ) {
                break;
            }
            contour.add(node);
            contourEdges.add(inputEdge.get(next));
            used.set(next, 1);
            current = next;
        }
        if ( !closed ) {
            lastClipAbandoned = TRUE;
            continue;
        }
        if ( simplify ) {
            removeInsertedNodes(contour, contourEdges, outDegree);
        }
        if ( contour.size() < 3 ) continue;
        if ( !emptyOutput ) outputRef->nextLoop();
        emptyOutput = FALSE;
        for ( i = 0; i < contour.size(); i++ ) {
            const long node = contour.get(i);
            outputRef->addVertex(nodeX.get(node), nodeY.get(node), nodeR.get(node), nodeG.get(node), nodeB.get(node));
        }
    }
}

/**
The part that follows another one in a contour of the result: the one going
out of its end that turns most to the left.
@param onlyUnused true to consider only the parts not walked yet
@return the part, or -1 if there is none
*/
long WeilerAthertonPolygonClipper::nextEdge(long edge, BOOLEAN onlyUnused, const ArrayList<long>& from,
    const ArrayList<long>& to, const ArrayList<long>& firstOut, const ArrayList<long>& nextOut,
    const ArrayList<int>& used)
{
    const long node = to.get(edge);
    const double inX = nodeX.get(node) - nodeX.get(from.get(edge));
    const double inY = nodeY.get(node) - nodeY.get(from.get(edge));
    long best = -1;
    double bestDot = 0;
    double bestCross = 0;
    BOOLEAN bestUpper = FALSE;
    for ( long candidate = firstOut.get(node); candidate >= 0; candidate = nextOut.get(candidate) ) {
        if ( onlyUnused && used.get(candidate) ) continue;
        const double outX = nodeX.get(to.get(candidate)) - nodeX.get(node);
        const double outY = nodeY.get(to.get(candidate)) - nodeY.get(node);
        // The turn, as a direction relative to the incoming one: its angle
        // is in (0, pi] in the upper half and in (-pi, 0] in the lower one
        const double dot = inX*outX + inY*outY;
        const double cross = inX*outY - inY*outX;
        const BOOLEAN upper = cross > 0 || (cross == 0 && dot < 0);
        BOOLEAN better = best < 0;
        if ( !better ) {
            if ( upper != bestUpper ) better = upper;
            else better = bestDot*cross - bestCross*dot > 0;
        }
        if ( better ) {
            best = candidate;
            bestDot = dot;
            bestCross = cross;
            bestUpper = upper;
        }
    }
    return best;
}

/**
Removes the nodes between two parts of the same input edge, if no other part
of the result goes out of them (a contour touching there would cross the
edge): the parts are again the input edge, and the contour keeps the
vertices of the operands and the nodes where it goes from an edge to
another one.
@param contourEdges the input edge of the part going out of each node
*/
void WeilerAthertonPolygonClipper::removeInsertedNodes(ArrayList<long>& contour, ArrayList<long>& contourEdges,
    const ArrayList<long>& outDegree)
{
    BOOLEAN changed = TRUE;
    while ( changed && contour.size() >= 3 ) {
        changed = FALSE;
        for ( long i = 0; i < contour.size() && contour.size() >= 3; i++ ) {
            const long previous = (i + contour.size() - 1) % contour.size();
            if ( outDegree.get(contour.get(i)) == 1 && contourEdges.get(previous) == contourEdges.get(i) ) {
                removeAt(contour, i);
                removeAt(contourEdges, i);
                i--;
                changed = TRUE;
            }
        }
    }
}

double WeilerAthertonPolygonClipper::orientation(long a, long b, long c)
{
    return (nodeX.get(b) - nodeX.get(a))*(nodeY.get(c) - nodeY.get(a)) -
        (nodeY.get(b) - nodeY.get(a))*(nodeX.get(c) - nodeX.get(a));
}

double WeilerAthertonPolygonClipper::distanceSquaredToSegment(double x, double y, long a, long b)
{
    const double ax = nodeX.get(a);
    const double ay = nodeY.get(a);
    double dx = nodeX.get(b) - ax;
    double dy = nodeY.get(b) - ay;
    const double length2 = dx*dx + dy*dy;
    double t = 0;
    if ( length2 > 0 ) {
        t = ((x - ax)*dx + (y - ay)*dy)/length2;
        if ( t < 0 ) t = 0;
        if ( t > 1 ) t = 1;
    }
    dx = ax + t*dx - x;
    dy = ay + t*dy - y;
    return dx*dx + dy*dy;
}
