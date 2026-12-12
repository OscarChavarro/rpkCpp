#ifndef __MONOTONE__
#define __MONOTONE__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/monotoneDecomposition/_Construct.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/monotoneDecomposition/_MonotoneChainNode.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/monotoneDecomposition/_VertexChain.h"
constexpr int TR_FROM_UP = 1;
constexpr int TR_FROM_DN = 2;

constexpr int TRI_LHS = 1;
constexpr int TRI_RHS = 2;

/**
Triangulation of a polygon from its trapezoidation, with the three stages of the
proof of the lemma 1 of [SEID1991].2. The first two are done together: the
trapezoids of the interior are visited from one of them, and a diagonal is added in
each one that has two vertices on its boundary that are not on the same side.
*/
class _Monotone {
  public:
    /// Three vertices, numbered from 1
    using Triangle = java::ArrayList<int>;

    static int monotonateTrapezoids(int n);
    static int triangulateMonotonePolygons(int numberOfVertices,
                                           int numberOfMonotonePolygons,
                                           java::ArrayList<Triangle> &op);

  private:
    static java::ArrayList<_MonotoneChainNode> monotoneChainNodes;
    static java::ArrayList<_VertexChain> vertexChains;
    static java::ArrayList<int> monotonePolygonEntryNode;
    static java::ArrayList<int> visitedTrapezoids;
    static java::ArrayList<int> reflexChain;
    static java::ArrayList<int> pendingTrapezoids;
    static int nextChainNodeIndex;
    static int nextMonotonePolygonIndex;
    static void prepareTables(int n);
    static int newMonotone();
    static int newChainElement();
    static bool isCloserEdge(const Vector2Dd &base, const Vector2Dd &a,
                             const Vector2Dd &b, const Vector2Dd &other);
    static int findSlot(const _VertexChain &vertex, const Vector2Dd &other);
    static int makeNewMonotonePolygon(int mcur, int v0, int v1);
    static void traversePolygon(int trnum, int from, int dir);
    static void visitLater(int mcur, int trnum, int from, int dir);
    static void visitTrapezoid(int mcur, int trnum, int from, int dir);
    static int triangulateSinglePolygon(int nvert, int posmax, int side,
                                        java::ArrayList<Triangle> &op);
    static void addTriangle(int numberOfVertices, int v0, int v1, int v2,
                            java::ArrayList<Triangle> &op);
};

#endif
