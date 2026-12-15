#include <cmath>

#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/surface/polygon/_Polygon2DContour.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/genericPolygonClipper/WeilerAthertonPolygonClipper.h"

const double WeilerAthertonPolygonClipper::CONTACT_FRACTION = 0.0001;
const long long WeilerAthertonPolygonClipper::PAIR_BASE = 4294967296LL;

WeilerAthertonPolygonClipper::WeilerAthertonPolygonClipper()
    : scale(0), contactDistance(0), originX(0), originY(0), clipPolyWA(0), subjectPolyWA(0), lastClipAbandoned(false), inputEdgeCount(0)
{
}

WeilerAthertonPolygonClipper::~WeilerAthertonPolygonClipper()
{
    if ( clipPolyWA ) delete clipPolyWA;
    if ( subjectPolyWA ) delete subjectPolyWA;
}

void WeilerAthertonPolygonClipper::unionPolygons(Polygon2D* polygonA, Polygon2D* polygonB, Polygon2D* unionPolyOut)
{
    if ( !polygonA || !polygonB || !unionPolyOut ) return;
    buildArrangement(polygonB, polygonA);
    walkContours(UNION, unionPolyOut, true);
}

void WeilerAthertonPolygonClipper::clipPolygons(Polygon2D* clipPoly, Polygon2D* subjectPoly, Polygon2D* innerPolyOut, Polygon2D* outerPolyOut)
{
    if ( !innerPolyOut || !outerPolyOut || !clipPoly || !subjectPoly ) return;
    buildArrangement(clipPoly, subjectPoly);
    walkContours(INTERSECTION, innerPolyOut, false);
    walkContours(DIFFERENCE, outerPolyOut, false);
}

bool WeilerAthertonPolygonClipper::isLastClipAbandoned() const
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
    bool found = false;
    double minX = 0, minY = 0, maxX = 0, maxY = 0;
    const Polygon2D* polygons[] = {&a, &b};
    for ( int p = 0; p < 2; ++p ) {
        for ( long i = 0; i < polygons[p]->loops.size(); ++i ) {
            const _Polygon2DContour* loop = polygons[p]->loops.get(i);
            for ( long j = 0; j < loop->vertices.size(); ++j ) {
                const Vertex2D& v = loop->vertices.get(j);
                if ( !found ) { minX = maxX = v.x; minY = maxY = v.y; found = true; }
                else {
                    if ( v.x < minX ) minX = v.x;
                    if ( v.x > maxX ) maxX = v.x;
                    if ( v.y < minY ) minY = v.y;
                    if ( v.y > maxY ) maxY = v.y;
                }
            }
        }
    }
    scale = std::sqrt((maxX - minX)*(maxX - minX) + (maxY - minY)*(maxY - minY));
    originX = minX;
    originY = minY;
}

long long WeilerAthertonPolygonClipper::pairKey(long a, long b)
{
    return (long long)a * PAIR_BASE + (long long)b;
}

/** @param inside bits of the inside of the subject and of the clip */
bool WeilerAthertonPolygonClipper::isInResult(int operation, int inside)
{
    const bool subject = (inside & (1 << SUBJECT)) != 0;
    const bool clip = (inside & (1 << CLIP)) != 0;
    switch ( operation ) {
      case INTERSECTION:
        return subject && clip;
      case DIFFERENCE:
        return subject && !clip;
      default:
        return subject || clip;
    }
}

void WeilerAthertonPolygonClipper::resetOutputPolygon(Polygon2D* polygon)
{
    for ( long int i = 0; i < polygon->loops.size(); ++i ) delete polygon->loops.get(i);
    polygon->loops.clear();
    polygon->nextLoop();
}

//= Arrangement ===============================================================

void WeilerAthertonPolygonClipper::buildArrangement(const Polygon2D* clipPoly, const Polygon2D* subjectPoly)
{
    lastClipAbandoned = false;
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
    computeBounds(*clipPoly, *subjectPoly);
    contactDistance = CONTACT_FRACTION * scale;
    addOperand(subjectPoly, SUBJECT);
    addOperand(clipPoly, CLIP);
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
void WeilerAthertonPolygonClipper::addOperand(const Polygon2D* polygon, int operand)
{
    for ( long i = 0; i < polygon->loops.size(); i++ ) {
        const _Polygon2DContour* contour = polygon->loops.get(i);
        java::ArrayList<long> nodes;
        for ( long j = 0; j < contour->vertices.size(); j++ ) {
            const Vertex2D& v = contour->vertices.get(j);
            long node = nodeAt(v.x, v.y, -1);
            if ( node < 0 ) {
                node = addNode(v.x, v.y, v.color.r(), v.color.g(), v.color.b(), 0);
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
        java::ArrayList<long> inputEdges;
        for ( long j = 0; j < nodes.size(); j++ ) {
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
    const long long column = cellCoordinate(x - originX);
    const long long row = cellCoordinate(y - originY);
    long found = -1;
    for ( long long i = column - 1; i <= column + 1; i++ ) {
        for ( long long j = row - 1; j <= row + 1; j++ ) {
            const java::ArrayList<long>* cell = nodeCells.get(i*PAIR_BASE + j);
            if ( !cell ) continue;
            for ( long k = 0; k < cell->size(); k++ ) {
                const long node = cell->get(k);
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
long long WeilerAthertonPolygonClipper::cellCoordinate(double offset)
{
    return (long long)std::floor(offset/contactDistance) + 2;
}

long long WeilerAthertonPolygonClipper::cellKey(long node)
{
    return cellCoordinate(nodeX.get(node) - originX)*PAIR_BASE + cellCoordinate(nodeY.get(node) - originY);
}

void WeilerAthertonPolygonClipper::addToCell(long node)
{
    if ( contactDistance <= 0 ) {
        return;
    }
    const long long key = cellKey(node);
    java::ArrayList<long>* cell = nodeCells.get(key);
    if ( cell ) {
        cell->add(node);
    }
    else {
        java::ArrayList<long> nodes;
        nodes.add(node);
        nodeCells.put(key, nodes);
    }
}

void WeilerAthertonPolygonClipper::removeFromCell(long node)
{
    if ( contactDistance <= 0 ) {
        return;
    }
    java::ArrayList<long>* cell = nodeCells.get(cellKey(node));
    cell->remove(cell->indexOf(node));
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
void WeilerAthertonPolygonClipper::removeRepeatedNodes(java::ArrayList<long>& nodes)
{
    bool changed = true;
    while ( changed ) {
        changed = false;
        const long n = nodes.size();
        for ( long i = 0; i < n; i++ ) {
            const long next = (i + 1) % n;
            const long previous = (i + n - 1) % n;
            if ( n >= 2 && nodes.get(i) == nodes.get(next) ) {
                nodes.remove(next);
                changed = true;
                break;
            }
            if ( n >= 3 && nodes.get(previous) == nodes.get(next) ) {
                if ( next > i ) {
                    nodes.remove(next);
                    nodes.remove(i);
                }
                else {
                    nodes.remove(i);
                    nodes.remove(next);
                }
                changed = true;
                break;
            }
        }
    }
}

/** @return twice the signed area of a contour, positive if counterclockwise */
double WeilerAthertonPolygonClipper::loopArea(const java::ArrayList<long>& nodes)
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
bool WeilerAthertonPolygonClipper::splitEdges()
{
    insertionLoop.clear();
    insertionPosition.clear();
    insertionNode.clear();
    insertionParameter.clear();

    // The pairs of parts with overlapping boxes (grown by the contact
    // distance), by a sweep from the lowest x to the highest one
    java::ArrayList<long> partLoop;
    java::ArrayList<long> partPosition;
    java::ArrayList<double> minX;
    java::ArrayList<double> maxX;
    java::ArrayList<double> minY;
    java::ArrayList<double> maxY;
    for ( long a = 0; a < loopNodes.size(); a++ ) {
        const java::ArrayList<long>& nodes = loopNodes.get(a);
        for ( long i = 0; i < nodes.size(); i++ ) {
            const long n0 = nodes.get(i);
            const long n1 = nodes.get((i + 1) % nodes.size());
            partLoop.add(a);
            partPosition.add(i);
            minX.add(java::Math::min(nodeX.get(n0), nodeX.get(n1)) - contactDistance);
            maxX.add(java::Math::max(nodeX.get(n0), nodeX.get(n1)) + contactDistance);
            minY.add(java::Math::min(nodeY.get(n0), nodeY.get(n1)) - contactDistance);
            maxY.add(java::Math::max(nodeY.get(n0), nodeY.get(n1)) + contactDistance);
        }
    }
    java::ArrayList<long> order;
    sortByKey(order, minX);
    java::ArrayList<long> active;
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
            active.remove(active.size() - 1);
        }
        active.add(part);
    }
    if ( insertionNode.size() == 0 ) {
        return false;
    }
    applyInsertions();
    return true;
}

/**
Stable merge sort of the indices of the keys, by the keys.
@param order receives the indices
*/
void WeilerAthertonPolygonClipper::sortByKey(java::ArrayList<long>& order, const java::ArrayList<double>& keys)
{
    const long n = keys.size();
    java::ArrayList<long> scratch;
    order.clear();
    for ( long i = 0; i < n; i++ ) {
        order.add(i);
        scratch.add(i);
    }
    for ( long width = 1; width < n; width *= 2 ) {
        for ( long begin = 0; begin < n; begin += 2*width ) {
            const long middle = java::Math::min(begin + width, n);
            const long end = java::Math::min(begin + 2*width, n);
            long a = begin;
            long b = middle;
            for ( long i = begin; i < end; i++ ) {
                if ( b == end || (a < middle && keys.get(order.get(a)) <= keys.get(order.get(b))) ) {
                    scratch.set(i, order.get(a++));
                }
                else {
                    scratch.set(i, order.get(b++));
                }
            }
        }
        for ( long i = 0; i < n; i++ ) {
            order.set(i, scratch.get(i));
        }
    }
}

void WeilerAthertonPolygonClipper::splitEdgePair(long loopA, long positionA, long loopB, long positionB)
{
    if ( loopInputEdges.get(loopA).get(positionA) == loopInputEdges.get(loopB).get(positionB) ) {
        return;
    }
    const java::ArrayList<long>& nodesA = loopNodes.get(loopA);
    const java::ArrayList<long>& nodesB = loopNodes.get(loopB);
    const long a0 = nodesA.get(positionA);
    const long a1 = nodesA.get((positionA + 1) % nodesA.size());
    const long b0 = nodesB.get(positionB);
    const long b1 = nodesB.get((positionB + 1) % nodesB.size());
    const double margin = contactDistance;
    if ( java::Math::max(nodeX.get(b0), nodeX.get(b1)) < java::Math::min(nodeX.get(a0), nodeX.get(a1)) - margin ||
         java::Math::min(nodeX.get(b0), nodeX.get(b1)) > java::Math::max(nodeX.get(a0), nodeX.get(a1)) + margin ||
         java::Math::max(nodeY.get(b0), nodeY.get(b1)) < java::Math::min(nodeY.get(a0), nodeY.get(a1)) - margin ||
         java::Math::min(nodeY.get(b0), nodeY.get(b1)) > java::Math::max(nodeY.get(a0), nodeY.get(a1)) + margin ) {
        return;
    }
    bool contact = false;
    if ( scheduleContact(b0, loopA, positionA, a0, a1) ) contact = true;
    if ( scheduleContact(b1, loopA, positionA, a0, a1) ) contact = true;
    if ( scheduleContact(a0, loopB, positionB, b0, b1) ) contact = true;
    if ( scheduleContact(a1, loopB, positionB, b0, b1) ) contact = true;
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
bool WeilerAthertonPolygonClipper::scheduleContact(long node, long loop, long position, long from, long to)
{
    if ( node == from || node == to ) {
        return false;
    }
    if ( distanceSquaredToSegment(nodeX.get(node), nodeY.get(node), from, to) >= contactDistance*contactDistance ) {
        return false;
    }
    scheduleInsertion(loop, position, node);
    return true;
}

/**
Inserts a node in both parts of edges if they cross. The color of a new node
comes from the first part, which is the one of the subject if only one of
them is.
*/
void WeilerAthertonPolygonClipper::scheduleCrossing(long loopS, long positionS, long loopC, long positionC)
{
    const java::ArrayList<long>& nodesS = loopNodes.get(loopS);
    const java::ArrayList<long>& nodesC = loopNodes.get(loopC);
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
    const long long key = edgeS < edgeC ? pairKey(edgeS, edgeC) : pairKey(edgeC, edgeS);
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
    const long long key = pairKey(loopInputEdges.get(loop).get(position), node);
    if ( insertedNodes.containsKey(key) ) {
        return;
    }
    insertedNodes.put(key, 1);
    const java::ArrayList<long>& nodes = loopNodes.get(loop);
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
    java::ArrayList<int> pass;
    for ( long i = 0; i < nodeX.size(); i++ ) {
        pass.add(0);
    }
    for ( long i = 0; i < insertionNode.size(); i++ ) {
        pass.set(insertionNode.get(i), pass.get(insertionNode.get(i)) + 1);
    }
    for ( long i = 0; i < insertionNode.size(); i++ ) {
        const long node = insertionNode.get(i);
        const long loop = insertionLoop.get(i);
        if ( loopOperand.get(loop) == SUBJECT && nodeVertexOf.get(node) == (1 << CLIP) &&
             nodeInsertions.get(node) == 0 && pass.get(node) == 1 ) {
            const java::ArrayList<long>& nodes = loopNodes.get(loop);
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
    for ( long i = 0; i < nodeX.size(); i++ ) {
        nodeInsertions.set(i, nodeInsertions.get(i) + pass.get(i));
    }
    java::ArrayList<long> order;
    java::ArrayList<long> scratch;
    for ( long i = 0; i < insertionNode.size(); i++ ) {
        order.add(i);
        scratch.add(i);
    }
    sortInsertions(order, scratch, 0, order.size());
    for ( long k = 0; k < order.size(); k++ ) {
        const long i = order.get(k);
        const long loop = insertionLoop.get(i);
        const long position = insertionPosition.get(i);
        java::ArrayList<long>& nodes = loopNodes.get(loop);
        java::ArrayList<long>& inputEdges = loopInputEdges.get(loop);
        nodes.add(position + 1, insertionNode.get(i));
        inputEdges.add(position + 1, inputEdges.get(position));
    }
}

bool WeilerAthertonPolygonClipper::isInsertionBefore(long a, long b)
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
void WeilerAthertonPolygonClipper::sortInsertions(java::ArrayList<long>& order, java::ArrayList<long>& scratch, long begin, long end)
{
    if ( end - begin < 2 ) {
        return;
    }
    const long middle = begin + (end - begin)/2;
    sortInsertions(order, scratch, begin, middle);
    sortInsertions(order, scratch, middle, end);
    long a = begin;
    long b = middle;
    for ( long i = begin; i < end; i++ ) {
        if ( b == end || (a < middle && !isInsertionBefore(order.get(b), order.get(a))) ) {
            scratch.set(i, order.get(a++));
        }
        else {
            scratch.set(i, order.get(b++));
        }
    }
    for ( long i = begin; i < end; i++ ) {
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
    java::HashMap<long long, long> groupOf;
    java::ArrayList<int> counts[2];
    java::ArrayList<long> partFrom;
    java::ArrayList<long> partTo;
    java::ArrayList<int> partOperand;
    java::ArrayList<long> partGroup;
    for ( long i = 0; i < loopNodes.size(); i++ ) {
        const java::ArrayList<long>& nodes = loopNodes.get(i);
        const int operand = loopOperand.get(i);
        for ( long j = 0; j < nodes.size(); j++ ) {
            const long a = nodes.get(j);
            const long b = nodes.get((j + 1) % nodes.size());
            if ( a == b ) continue;
            const long low = a < b ? a : b;
            const long high = a < b ? b : a;
            const long long key = pairKey(low, high);
            const long* found = groupOf.get(key);
            long group;
            if ( found ) {
                group = *found;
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
    java::ArrayList<double> partMinX;
    java::ArrayList<double> partMaxX;
    java::ArrayList<double> partMinY;
    java::ArrayList<double> partMaxY;
    for ( long p = 0; p < partFrom.size(); p++ ) {
        const long a = partFrom.get(p);
        const long b = partTo.get(p);
        partMinX.add(java::Math::min(nodeX.get(a), nodeX.get(b)));
        partMaxX.add(java::Math::max(nodeX.get(a), nodeX.get(b)));
        partMinY.add(java::Math::min(nodeY.get(a), nodeY.get(b)));
        partMaxY.add(java::Math::max(nodeY.get(a), nodeY.get(b)));
    }
    const long buckets = 2*(long)std::ceil(std::sqrt((double)partFrom.size())) + 1;
    java::ArrayList<long> rowStart;
    java::ArrayList<long> rowParts;
    java::ArrayList<long> columnStart;
    java::ArrayList<long> columnParts;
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
        const bool alongX = std::fabs(dy) >= std::fabs(dx);
        const bool rayAtRight = alongX ? dy > 0 : dx < 0;
        bool inside[2] = {false, false};
        const long bucket = alongX ? bucketOf(y, rowOrigin, rowHeight, buckets) :
            bucketOf(x, columnOrigin, columnWidth, buckets);
        const java::ArrayList<long>& start = alongX ? rowStart : columnStart;
        const java::ArrayList<long>& parts = alongX ? rowParts : columnParts;
        for ( long k = start.get(bucket); k < start.get(bucket + 1); k++ ) {
            const long p = parts.get(k);
            if ( partGroup.get(p) == g ) continue;
            const long a = partFrom.get(p);
            const long b = partTo.get(p);
            const double ax = nodeX.get(a);
            const double ay = nodeY.get(a);
            const double bx = nodeX.get(b);
            const double by = nodeY.get(b);
            bool crosses;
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
            const bool rayside = inside[operand];
            const bool other = (counts[operand].get(g) % 2 != 0) ? !rayside : rayside;
            const bool atRight = rayAtRight ? rayside : other;
            const bool atLeft = rayAtRight ? other : rayside;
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
void WeilerAthertonPolygonClipper::bucketParts(const java::ArrayList<double>& low, const java::ArrayList<double>& high,
    long buckets, java::ArrayList<long>& start, java::ArrayList<long>& parts, double* origin, double* size)
{
    double minimum = 0;
    double maximum = 0;
    for ( long p = 0; p < low.size(); p++ ) {
        if ( p == 0 || low.get(p) < minimum ) minimum = low.get(p);
        if ( p == 0 || high.get(p) > maximum ) maximum = high.get(p);
    }
    *origin = minimum;
    *size = (maximum - minimum)/buckets;
    start.clear();
    parts.clear();
    for ( long b = 0; b <= buckets; b++ ) {
        start.add(0);
    }
    for ( long p = 0; p < low.size(); p++ ) {
        const long last = bucketOf(high.get(p), *origin, *size, buckets);
        for ( long b = bucketOf(low.get(p), *origin, *size, buckets); b <= last; b++ ) {
            start.set(b + 1, start.get(b + 1) + 1);
        }
    }
    for ( long b = 0; b < buckets; b++ ) {
        start.set(b + 1, start.get(b + 1) + start.get(b));
    }
    java::ArrayList<long> next;
    for ( long b = 0; b <= buckets; b++ ) {
        next.add(start.get(b));
    }
    for ( long k = 0; k < start.get(buckets); k++ ) {
        parts.add(0);
    }
    for ( long p = 0; p < low.size(); p++ ) {
        const long last = bucketOf(high.get(p), *origin, *size, buckets);
        for ( long b = bucketOf(low.get(p), *origin, *size, buckets); b <= last; b++ ) {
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
    const double position = std::floor((value - origin)/size);
    if ( position < 0 ) return 0;
    if ( position > buckets - 1 ) return buckets - 1;
    return (long)position;
}

/** Builds the contours of `getClipPolyWA` and `getSubjectPolyWA` */
void WeilerAthertonPolygonClipper::buildPolygonsWA()
{
    if ( clipPolyWA ) { delete clipPolyWA; clipPolyWA = 0; }
    if ( subjectPolyWA ) { delete subjectPolyWA; subjectPolyWA = 0; }
    java::ArrayList<int> usedBy;
    java::ArrayList<_DoubleLinkedListNode<_VertexNode2D>*> subjectNodes;
    java::ArrayList<_DoubleLinkedListNode<_VertexNode2D>*> clipNodes;
    for ( long i = 0; i < nodeX.size(); i++ ) {
        usedBy.add(0);
        subjectNodes.add(0);
        clipNodes.add(0);
    }
    for ( long i = 0; i < loopNodes.size(); i++ ) {
        const java::ArrayList<long>& nodes = loopNodes.get(i);
        for ( long j = 0; j < nodes.size(); j++ ) {
            usedBy.set(nodes.get(j), usedBy.get(nodes.get(j)) | (1 << loopOperand.get(i)));
        }
    }
    subjectPolyWA = buildPolygonWA(SUBJECT, usedBy, subjectNodes);
    clipPolyWA = buildPolygonWA(CLIP, usedBy, clipNodes);
    for ( long i = 0; i < nodeX.size(); i++ ) {
        if ( subjectNodes.get(i) && clipNodes.get(i) ) {
            subjectNodes.get(i)->data.pairNode = clipNodes.get(i);
            clipNodes.get(i)->data.pairNode = subjectNodes.get(i);
        }
    }
}

_Polygon2DWA* WeilerAthertonPolygonClipper::buildPolygonWA(int operand, const java::ArrayList<int>& usedBy,
    java::ArrayList<_DoubleLinkedListNode<_VertexNode2D>*>& firstNodes)
{
    _Polygon2DWA* polygon = new _Polygon2DWA();
    bool first = true;
    for ( long i = 0; i < loopNodes.size(); i++ ) {
        if ( loopOperand.get(i) != operand ) continue;
        if ( !first ) polygon->nextLoop();
        first = false;
        _Polygon2DContourWA* contour = polygon->loops.get(polygon->loops.size() - 1);
        const java::ArrayList<long>& nodes = loopNodes.get(i);
        for ( long j = 0; j < nodes.size(); j++ ) {
            const long node = nodes.get(j);
            contour->addVertex(nodeX.get(node), nodeY.get(node), nodeR.get(node), nodeG.get(node), nodeB.get(node));
        }
        contour->isHole = loopArea(nodes) < 0;
        _DoubleLinkedListNode<_VertexNode2D>* listNode = contour->vertices.getHead();
        for ( long j = 0; j < nodes.size(); j++ ) {
            const long node = nodes.get(j);
            if ( (nodeVertexOf.get(node) & (1 << operand)) == 0 ) {
                listNode->data.flags = INSERTED_CUT;
            }
            if ( usedBy.get(node) == 3 ) {
                contour->isClipped = true;
            }
            if ( firstNodes.get(node) == 0 ) {
                firstNodes.set(node, listNode);
            }
            listNode = listNode->next;
        }
    }
    return polygon;
}

//= Walk ======================================================================

/**
Walks the parts of the result of an operation into the contours of `output`.
@param simplify true to remove the nodes between two collinear parts
*/
void WeilerAthertonPolygonClipper::walkContours(int operation, Polygon2D* output, bool simplify)
{
    // The groups with the result at one side, with the result at their left
    java::ArrayList<long> from;
    java::ArrayList<long> to;
    java::ArrayList<long> inputEdge;
    for ( long g = 0; g < groupFrom.size(); g++ ) {
        const bool left = isInResult(operation, groupLeft.get(g));
        const bool right = isInResult(operation, groupRight.get(g));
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
    resetOutputPolygon(output);

    // Outgoing parts of each node, in their order
    java::ArrayList<long> firstOut;
    java::ArrayList<long> nextOut;
    java::ArrayList<int> used;
    java::ArrayList<int> outDegree;
    for ( long i = 0; i < nodeX.size(); i++ ) {
        firstOut.add(-1);
        outDegree.add(0);
    }
    for ( long i = 0; i < from.size(); i++ ) {
        nextOut.add(-1);
        used.add(0);
    }
    for ( long i = from.size() - 1; i >= 0; i-- ) {
        nextOut.set(i, firstOut.get(from.get(i)));
        firstOut.set(from.get(i), i);
        outDegree.set(from.get(i), outDegree.get(from.get(i)) + 1);
    }

    bool emptyOutput = true;
    for ( long start = 0; start < from.size(); start++ ) {
        if ( used.get(start) ) continue;
        // The nodes, and the input edge of the part going out of each one
        java::ArrayList<long> contour;
        java::ArrayList<long> contourEdges;
        bool closed = false;
        long current = start;
        used.set(start, 1);
        contour.add(from.get(start));
        contourEdges.add(inputEdge.get(start));
        while ( true ) {
            const long node = to.get(current);
            const long next = nextEdge(current, true, from, to, firstOut, nextOut, used);
            if ( node == from.get(start) &&
                 (next < 0 || nextEdge(current, false, from, to, firstOut, nextOut, used) == start) ) {
                closed = true;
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
            lastClipAbandoned = true;
            continue;
        }
        if ( simplify ) {
            removeInsertedNodes(contour, contourEdges, outDegree);
        }
        if ( contour.size() < 3 ) continue;
        if ( !emptyOutput ) output->nextLoop();
        emptyOutput = false;
        for ( long i = 0; i < contour.size(); i++ ) {
            const long node = contour.get(i);
            output->addVertex(nodeX.get(node), nodeY.get(node), nodeR.get(node), nodeG.get(node), nodeB.get(node));
        }
    }
}

/**
The part that follows another one in a contour of the result: the one going
out of its end that turns most to the left.
@param onlyUnused true to consider only the parts not walked yet
@return the part, or -1 if there is none
*/
long WeilerAthertonPolygonClipper::nextEdge(long edge, bool onlyUnused, const java::ArrayList<long>& from,
    const java::ArrayList<long>& to, const java::ArrayList<long>& firstOut, const java::ArrayList<long>& nextOut,
    const java::ArrayList<int>& used)
{
    const long node = to.get(edge);
    const double inX = nodeX.get(node) - nodeX.get(from.get(edge));
    const double inY = nodeY.get(node) - nodeY.get(from.get(edge));
    long best = -1;
    double bestDot = 0;
    double bestCross = 0;
    bool bestUpper = false;
    for ( long candidate = firstOut.get(node); candidate >= 0; candidate = nextOut.get(candidate) ) {
        if ( onlyUnused && used.get(candidate) ) continue;
        const double outX = nodeX.get(to.get(candidate)) - nodeX.get(node);
        const double outY = nodeY.get(to.get(candidate)) - nodeY.get(node);
        // The turn, as a direction relative to the incoming one: its angle
        // is in (0, pi] in the upper half and in (-pi, 0] in the lower one
        const double dot = inX*outX + inY*outY;
        const double cross = inX*outY - inY*outX;
        const bool upper = cross > 0 || (cross == 0 && dot < 0);
        bool better = best < 0;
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
void WeilerAthertonPolygonClipper::removeInsertedNodes(java::ArrayList<long>& contour, java::ArrayList<long>& contourEdges,
    const java::ArrayList<int>& outDegree)
{
    bool changed = true;
    while ( changed && contour.size() >= 3 ) {
        changed = false;
        for ( long i = 0; i < contour.size() && contour.size() >= 3; i++ ) {
            const long previous = (i + contour.size() - 1) % contour.size();
            if ( outDegree.get(contour.get(i)) == 1 && contourEdges.get(previous) == contourEdges.get(i) ) {
                contour.remove(i);
                contourEdges.remove(i);
                i--;
                changed = true;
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
