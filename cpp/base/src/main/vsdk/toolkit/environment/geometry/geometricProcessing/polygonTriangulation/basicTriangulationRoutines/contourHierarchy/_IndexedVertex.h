#ifndef __INDEXED_VERTEX__
#define __INDEXED_VERTEX__

/**
Vertex of a contour, with its position in the input polygon (all the contours
concatenated, from 0).
*/
class _IndexedVertex {
  public:
    double x;
    double y;
    int originalIndex;

    // Only used by ArrayList
    _IndexedVertex() : x(0.0), y(0.0), originalIndex(0) {}
    _IndexedVertex(double inX, double inY, int inOriginalIndex)
        : x(inX), y(inY), originalIndex(inOriginalIndex) {}
};

#endif
