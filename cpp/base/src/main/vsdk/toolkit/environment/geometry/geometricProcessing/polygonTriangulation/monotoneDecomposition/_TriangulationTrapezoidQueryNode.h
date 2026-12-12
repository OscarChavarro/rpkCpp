#ifndef __TRIANGULATION_TRAPEZOID_QUERY_NODE__
#define __TRIANGULATION_TRAPEZOID_QUERY_NODE__

#include "vsdk/toolkit/common/linealAlgebra/Vector2Dd.h"

/**
Node of the query structure Q(S) of [SEID1991].3.
*/
class _TriangulationTrapezoidQueryNode {
  public:
    int queryNodeType;
    int segmentIndex;
    Vector2Dd splitPoint;
    int trapezoidIndex;
    _TriangulationTrapezoidQueryNode *parent;
    _TriangulationTrapezoidQueryNode *leftChild;
    _TriangulationTrapezoidQueryNode *rightChild;

    _TriangulationTrapezoidQueryNode()
        : queryNodeType(0), segmentIndex(0), splitPoint(), trapezoidIndex(0),
          parent(nullptr), leftChild(nullptr), rightChild(nullptr) {}

    /**
    A vertex of T(S) belongs to several trapezoids: the one that is found is the
    one where the segment to the other point starts.
    */
    int locateEndpoint(Vector2Dd *queryPoint, Vector2Dd *otherPoint);
};

#endif
