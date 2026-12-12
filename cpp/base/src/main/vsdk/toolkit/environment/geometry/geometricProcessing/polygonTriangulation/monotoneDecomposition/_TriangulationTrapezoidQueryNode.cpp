#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/monotoneDecomposition/_Construct.h"
int _TriangulationTrapezoidQueryNode::locateEndpoint(Vector2Dd *queryPoint,
                                                     Vector2Dd *otherPoint) {
    _TriangulationTrapezoidQueryNode *node = this;

    while (node->queryNodeType != T_SINK) {
        Vector2Dd *point = queryPoint;
        bool isRight;
        if (node->queryNodeType == T_Y) {
            if (_Construct::equalTo(queryPoint, &node->splitPoint))
                point = otherPoint;
            isRight = _Construct::greaterThan(point, &node->splitPoint);
        } else {
            _TriangulationSegment *key = &_Construct::segmentAt(node->segmentIndex);
            if (_Construct::equalTo(queryPoint, &key->startPoint) ||
                _Construct::equalTo(queryPoint, &key->endPoint))
                point = otherPoint;
            isRight = !_Construct::isLeftOf(node->segmentIndex, point);
        }
        node = isRight ? node->rightChild : node->leftChild;
    }
    return node->trapezoidIndex;
}
