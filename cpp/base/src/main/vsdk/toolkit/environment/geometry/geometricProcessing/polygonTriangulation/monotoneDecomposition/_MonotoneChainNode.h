#ifndef __MONOTONE_CHAIN_NODE__
#define __MONOTONE_CHAIN_NODE__

class _MonotoneChainNode {
  public:
    int vertexIndex;
    int nextNodeIndex;
    int previousNodeIndex;
    bool isMarked;

    _MonotoneChainNode() : vertexIndex(0), nextNodeIndex(0),
        previousNodeIndex(0), isMarked(false) {}
};

#endif
