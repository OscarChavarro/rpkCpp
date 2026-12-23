#ifndef __DENSITY_HIT__
#define __DENSITY_HIT__

#include "vsdk/toolkit/common/color/ColorRgb.h"

/**
Class DensityBuffer : class for storing sample hits on screen
New samples are added with 'Add'. 'reconstruct' reconstructs
an approximation to the sampled function into a screen buffer
*/
class DensityHit {
  public:
    double x; // Screen/Polygon Coordinates
    double y;
    ColorRgb color; // Estimate of the function, NOT divided by number of samples

    DensityHit();
    void init(double inX, double inY, const ColorRgb &col);
    explicit DensityHit(double inX, double inY, const ColorRgb &col);
};

inline
DensityHit::DensityHit(): x(), y() {
}

inline
DensityHit::DensityHit(double inX, double inY, const ColorRgb &col): x(), y() {
    init(inX, inY, col);
}

inline void
DensityHit::init(double inX, double inY, const ColorRgb &col) {
    x = inX;
    y = inY;
    color = col;
}

#endif
