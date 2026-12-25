#ifndef __VERTEX_NODE_2_D__
#define __VERTEX_NODE_2_D__

#include "vsdk/toolkit/common/color/ColorRgb.h"
template <class E> class _DoubleLinkedListNode;

class _VertexNode2D {
private:
    double x;
    double y;
    ColorRgb color;
    unsigned char flags;
    /// ARENA: node of a contour of the other `_Polygon2DWA`; deleted with that polygon.
    _DoubleLinkedListNode<_VertexNode2D>* pairNodeRef;

public:
    _VertexNode2D() : x(0), y(0), color(), flags(0), pairNodeRef(0) {}
    _VertexNode2D(double x, double y) : x(x), y(y), color(), flags(0), pairNodeRef(0) {}
    _VertexNode2D(double x, double y, double r, double g, double b)
        : x(x), y(y), color(r, g, b), flags(0), pairNodeRef(0) {}
    _VertexNode2D(const _VertexNode2D& other)
        : x(other.x), y(other.y), color(other.color.r(), other.color.g(), other.color.b()),
          flags(other.flags), pairNodeRef(other.pairNodeRef) {}

    double getX() const { return x; }
    double getY() const { return y; }
    const ColorRgb &getColor() const { return color; }
    unsigned char getFlags() const { return flags; }
    void setFlags(unsigned char value) { flags = value; }
    /// ARENA (return): node of a contour of the other `_Polygon2DWA`; deleted with that polygon.
    _DoubleLinkedListNode<_VertexNode2D> *getPairNode() const { return pairNodeRef; }
    /// ARENA: `valueRef`: node of a contour of the other `_Polygon2DWA`; deleted with that polygon.
    void setPairNode(_DoubleLinkedListNode<_VertexNode2D> *valueRef) { pairNodeRef = valueRef; }
};

#endif
