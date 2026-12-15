#ifndef __WEILER_ATHERTON_POLYGON_CLIPPER__
#define __WEILER_ATHERTON_POLYGON_CLIPPER__

#include "java/util/ArrayList.h"
#include "java/util/HashMap.h"
#include "vsdk/toolkit/environment/geometry/surface/polygon/Polygon2D.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/genericPolygonClipper/_CircularDoubleLinkedList.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/genericPolygonClipper/_DoubleLinkedListNode.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/genericPolygonClipper/_Polygon2DContourWA.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/genericPolygonClipper/_Polygon2DWA.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/genericPolygonClipper/_VertexNode2D.h"

/**
Boolean operations between two polygons in the plane, in the way of Weiler
and Atherton: the contours of both operands get the points where they cross
or touch as shared nodes, and the contours of the result are walked over the
parts of the edges of both operands, going from one to the other at the
shared nodes.

An operand is any set of contours, and a point is inside it when it is
inside an odd number of its contours: the orientation of the contours does
not matter, and they can touch, cross or overlap each other or themselves.
In the result the interior is at the left of each contour (outer contours
counterclockwise, holes clockwise), and the contours do not cross.

The operation has three steps, none of them with a limit other than the
memory:

1. Arrangement. The vertices at less than the contact distance (a fraction
   of the diagonal of the combined bounding box of the operands) are one
   node, at the first of them (a vertex of the subject, if any). A node at
   less than the contact distance of an edge is inserted in it, and two
   edges that cross get a new node in both. A vertex of the clip inserted in
   one edge of the subject moves to that edge, so that the subject keeps its
   shape where the clip touches it. This is repeated until nothing changes:
   each input edge receives each node at most once, and each pair of input
   edges at most one crossing node, so it ends.
2. Classification. The parts of the edges between nodes are grouped by
   their ends (parts over the same two nodes are one group). For each group
   and each operand, the inside of the operand at each side of the group is
   found by a ray from the middle of the group, which does not cross the
   parts of the group: they change the inside an odd or an even number of
   times.
3. Walk. A group with the result at only one side is a part of the result,
   oriented with the result at its left. The parts are walked into
   contours: from each node the walk takes the part which turns most to the
   left, which keeps the contours separated at the nodes where they touch.
   Each part is walked once, so the walk ends.

`isLastClipAbandoned` tells if a walk found a part without continuation,
which only an inconsistent classification (a rounding error in a nearly
degenerate arrangement) can give.
*/
class WeilerAthertonPolygonClipper {
private:
    // Flag of the nodes of `getClipPolyWA` and `getSubjectPolyWA` that are
    // not vertices of their operand (the flags 0x01 and 0x02 are free)
    enum { INSERTED_CUT = 0x04 };
    // Operands, also used as bits of the inside of both
    enum { SUBJECT = 0, CLIP = 1 };
    // Operations
    enum { INTERSECTION = 0, DIFFERENCE = 1, UNION = 2 };
    static const double CONTACT_FRACTION;
    static const long long PAIR_BASE;

    double scale;
    double contactDistance;
    // Lower corner of the operands, origin of the cells of the nodes
    double originX;
    double originY;
    // Nodes in square cells as large as the contact distance
    java::HashMap<long long, java::ArrayList<long> > nodeCells;
    _Polygon2DWA* clipPolyWA;
    _Polygon2DWA* subjectPolyWA;
    bool lastClipAbandoned;

    // Nodes: coordinates, color, the operands (bits) with a vertex there, and
    // the times each one was inserted in an edge
    java::ArrayList<double> nodeX;
    java::ArrayList<double> nodeY;
    java::ArrayList<double> nodeR;
    java::ArrayList<double> nodeG;
    java::ArrayList<double> nodeB;
    java::ArrayList<int> nodeVertexOf;
    java::ArrayList<int> nodeInsertions;

    // Contours of both operands as nodes; for each part of an edge, the
    // input edge it comes from
    java::ArrayList<java::ArrayList<long> > loopNodes;
    java::ArrayList<java::ArrayList<long> > loopInputEdges;
    java::ArrayList<int> loopOperand;
    long inputEdgeCount;

    // Keys (input edge, node) inserted, and (input edge, input edge) cut
    java::HashMap<long long, int> insertedNodes;
    java::HashMap<long long, int> crossedEdges;

    // Insertions of one pass of the arrangement
    java::ArrayList<long> insertionLoop;
    java::ArrayList<long> insertionPosition;
    java::ArrayList<long> insertionNode;
    java::ArrayList<double> insertionParameter;

    // Groups of parts of edges, from their lower node to the higher one, and
    // the inside of both operands (bits) at their left and at their right
    java::ArrayList<long> groupFrom;
    java::ArrayList<long> groupTo;
    java::ArrayList<int> groupLeft;
    java::ArrayList<int> groupRight;
    // Input edge of the first part of each group
    java::ArrayList<long> groupInputEdge;

    static void sortByKey(java::ArrayList<long>& order, const java::ArrayList<double>& keys);
    static void bucketParts(const java::ArrayList<double>& low, const java::ArrayList<double>& high, long buckets,
        java::ArrayList<long>& start, java::ArrayList<long>& parts, double* origin, double* size);
    static long bucketOf(double value, double origin, double size, long buckets);
    static long long pairKey(long a, long b);
    static bool isInResult(int operation, int inside);
    static void resetOutputPolygon(Polygon2D* polygon);

    void computeBounds(const Polygon2D& a, const Polygon2D& b);
    long long cellCoordinate(double offset);
    long long cellKey(long node);
    void addToCell(long node);
    void removeFromCell(long node);
    void buildArrangement(const Polygon2D* clipPoly, const Polygon2D* subjectPoly);
    void addOperand(const Polygon2D* polygon, int operand);
    long nodeAt(double x, double y, long excluded);
    long addNode(double x, double y, double r, double g, double b, int vertexOf);
    void removeRepeatedNodes(java::ArrayList<long>& nodes);
    double loopArea(const java::ArrayList<long>& nodes);
    bool splitEdges();
    void splitEdgePair(long loopA, long positionA, long loopB, long positionB);
    bool scheduleContact(long node, long loop, long position, long from, long to);
    void scheduleCrossing(long loopA, long positionA, long loopB, long positionB);
    void scheduleInsertion(long loop, long position, long node);
    void applyInsertions();
    bool isInsertionBefore(long a, long b);
    void sortInsertions(java::ArrayList<long>& order, java::ArrayList<long>& scratch, long begin, long end);
    void classifyGroups();
    void buildPolygonsWA();
    _Polygon2DWA* buildPolygonWA(int operand, const java::ArrayList<int>& usedBy,
        java::ArrayList<_DoubleLinkedListNode<_VertexNode2D>*>& firstNodes);
    void walkContours(int operation, Polygon2D* output, bool simplify);
    long nextEdge(long edge, bool onlyUnused, const java::ArrayList<long>& from, const java::ArrayList<long>& to,
        const java::ArrayList<long>& firstOut, const java::ArrayList<long>& nextOut, const java::ArrayList<int>& used);
    void removeInsertedNodes(java::ArrayList<long>& contour, java::ArrayList<long>& contourEdges,
        const java::ArrayList<int>& outDegree);
    double orientation(long a, long b, long c);
    double distanceSquaredToSegment(double x, double y, long a, long b);

public:
    WeilerAthertonPolygonClipper();
    ~WeilerAthertonPolygonClipper();
    /**
    @param unionPolyOut receives the points inside `polygonA` or `polygonB`;
    its contours have the vertices of the operands and the nodes where they
    go from an edge to another one
    */
    void unionPolygons(Polygon2D* polygonA, Polygon2D* polygonB, Polygon2D* unionPolyOut);
    /**
    @param innerPolyOut receives the points inside both polygons
    @param outerPolyOut receives the points of `subjectPoly` outside
    `clipPoly`
    */
    void clipPolygons(Polygon2D* clipPoly, Polygon2D* subjectPoly, Polygon2D* innerPolyOut, Polygon2D* outerPolyOut);
    /**
    @return true if a walk of the last operation found a part of the result
    without continuation, so its output is not complete
    */
    bool isLastClipAbandoned() const;
    /**
    @return the contours of the clip polygon of the last operation, with the
    nodes of the arrangement: the ones shared with the other operand have
    their `pairNode`, and the inserted ones the flag 0x04
    */
    _Polygon2DWA* getClipPolyWA();
    _Polygon2DWA* getSubjectPolyWA();
};

#endif
