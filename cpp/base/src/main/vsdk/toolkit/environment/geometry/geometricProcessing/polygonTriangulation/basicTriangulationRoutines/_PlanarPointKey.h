#ifndef PLANAR_POINT_KEY_H
#define PLANAR_POINT_KEY_H

// Orders points by x, and then by y. Positive and negative zeros are equal.
class _PlanarPointKey {
public:
    double x;
    double y;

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

#endif
