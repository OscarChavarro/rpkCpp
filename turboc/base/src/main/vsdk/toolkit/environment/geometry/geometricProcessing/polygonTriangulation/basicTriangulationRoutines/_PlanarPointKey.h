#ifndef PLANAR_POINT_KEY_H
#define PLANAR_POINT_KEY_H

#include "java/util/Comparator.h"

// Orders points by x, and then by y. Positive and negative zeros are equal.
class _PlanarPointKey {
public:
    double x;
    double y;

    // Only used by ArrayList
    _PlanarPointKey() : x(0.0), y(0.0) {}
    _PlanarPointKey(double px, double py) : x(px), y(py) {}

    int compareTo(const _PlanarPointKey& other) const
    {
        if (x != other.x) {
            return x < other.x ? -1 : 1;
        }
        if (y != other.y) {
            return y < other.y ? -1 : 1;
        }
        return 0;
    }
};

inline int _naturalOrderValueLess(const _PlanarPointKey& a, const _PlanarPointKey& b)
{
    return a.compareTo(b) < 0;
}

#endif
