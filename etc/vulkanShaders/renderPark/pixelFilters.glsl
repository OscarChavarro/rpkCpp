#ifndef RPK_PIXEL_FILTERS_GLSL
#define RPK_PIXEL_FILTERS_GLSL

#include "common/real.glsl"

// RenderPark's pixel filters (raycasting/common/*Filter): they move a uniform
// sample of the unit square. Box and tent have the operations of the CPU; the
// Gaussian ones use the exp, log, sin and cos of real.glsl, which are not
// those of the C library.

// RayMatterFilterType
const int PIXEL_FILTER_BOX = 0;
const int PIXEL_FILTER_TENT = 1;
const int PIXEL_FILTER_GAUSS = 2;
const int PIXEL_FILTER_GAUSS2 = 3;

void tentFilterSample(inout real xi1, inout real xi2)
{
    precise real x = abs(real(2.0) * xi1 - real(1.0));
    real sx = xi1 < real(0.5) ? real(-1.0) : real(1.0);
    precise real y = abs(real(2.0) * xi2 - real(1.0));
    real sy = xi2 < real(0.5) ? real(-1.0) : real(1.0);
    if ( x > y ) {
        precise real a = (sx * sqrt(x)) + real(0.5);
        xi1 = a;
        precise real b = (a * y) + real(0.5);
        xi2 = b;
    } else {
        precise real b = (sy * sqrt(y)) + real(0.5);
        xi2 = b;
        precise real a = (b * x) + real(0.5);
        xi1 = a;
    }
}

void normalFilterSample(real sigma, real dist, inout real xi1, inout real xi2)
{
    precise real s = dist / sigma;
    precise real r = xi1 * rexp(s * s * real(-0.5));
    real a = xi2;
    precise real radius = sqrt(real(-2.0) * rlog(r));
    precise real angle = real(2.0) * REAL_PI * a;
    precise real x = sigma * (radius * rcos(angle)) + real(0.5);
    precise real y = sigma * (radius * rsin(angle)) + real(0.5);
    xi1 = x;
    xi2 = y;
}

void pixelFilterSample(int kind, inout real xi1, inout real xi2)
{
    if ( kind == PIXEL_FILTER_TENT ) {
        tentFilterSample(xi1, xi2);
    } else if ( kind == PIXEL_FILTER_GAUSS ) {
        normalFilterSample(real(0.70710678LF), real(2.0), xi1, xi2);
    } else if ( kind == PIXEL_FILTER_GAUSS2 ) {
        normalFilterSample(real(0.5), real(1.5), xi1, xi2);
    }
}

#endif
