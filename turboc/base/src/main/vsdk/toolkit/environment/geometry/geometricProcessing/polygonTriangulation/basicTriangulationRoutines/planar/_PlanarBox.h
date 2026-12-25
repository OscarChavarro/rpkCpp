#ifndef PLANAR_BOX_H
#define PLANAR_BOX_H

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector2Dd.h"

// Closed rectangle with its sides parallel to the axes.
class _PlanarBox {
private:
    static double advance(double value, int steps);

private:
    double xMin;
    double yMin;
    double xMax;
    double yMax;

public:
    explicit _PlanarBox(const Vector2Dd& point);

    void include(const Vector2Dd& point);

    // Moves each side outwards by the given number of representable numbers.
    void dilate(int steps);

    BOOLEAN contains(const Vector2Dd& point) const;

    // Whether the maximum of each coordinate is at most the given number of
    // representable numbers above the minimum.
    BOOLEAN isWithin(int steps) const;

    double getXMin() const { return xMin; }
    double getYMin() const { return yMin; }
    double getXMax() const { return xMax; }
    double getYMax() const { return yMax; }
};

#endif
