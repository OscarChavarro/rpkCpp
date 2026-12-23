#ifndef __COEFFICIENTSMCRAD__
#define __COEFFICIENTSMCRAD__

#include "vsdk/toolkit/common/color/ColorRgbMutable.h"
#include "vsdk/toolkit/raycasting/stochasticRaytracing/Basismcrad.h"
#include "vsdk/toolkit/raycasting/stochasticRaytracing/StochasticRadiosityElement.h"

class Coefficientsmcrad{
  private:
    static StochasticRadiosityBasis *actualBasis(const StochasticRadiosityElement *elem);

  public:
    static void stchsRadClearCoeff(ColorRgbMutable *c, const StochasticRadiosityBasis *galerkinBasis);

    static void stchsRadCopyCoeff(ColorRgbMutable *dst, const ColorRgbMutable *src, const StochasticRadiosityBasis *galerkinBasis);

    static void stchsRadAddCoeff(ColorRgbMutable *dst, const ColorRgbMutable *extra, const StochasticRadiosityBasis *galerkinBasis);

    static void stchsRadScaleCoeff(double scale, ColorRgbMutable *color, const StochasticRadiosityBasis *galerkinBasis);

    static void stchsRadMltplCoeff(const ColorRgbMutable &color, ColorRgbMutable *coefficients, const StochasticRadiosityBasis *galerkinBasis);

    static void initCoefficients(StochasticRadiosityElement *elem);
    static void disposeCoefficients(StochasticRadiosityElement *elem);
    static void allocCoefficients(StochasticRadiosityElement *elem);
    static void reAllocCoefficients(StochasticRadiosityElement *elem);
};

inline void
Coefficientsmcrad::stchsRadClearCoeff(ColorRgbMutable *c, const StochasticRadiosityBasis *galerkinBasis) {
    for ( int i = 0; i < galerkinBasis->size; i++){ c[i].clear();
    }
}

inline void
Coefficientsmcrad::stchsRadCopyCoeff(ColorRgbMutable *dst, const ColorRgbMutable *src, const StochasticRadiosityBasis *galerkinBasis) {
    for ( int i = 0; i < galerkinBasis->size; i++){ dst[i] = src[i];
    }
}

inline void
Coefficientsmcrad::stchsRadAddCoeff(ColorRgbMutable *dst, const ColorRgbMutable *extra, const StochasticRadiosityBasis *galerkinBasis) {
    for ( int i = 0; i < galerkinBasis->size; i++){ dst[i].add(dst[i], extra[i]);
    }
}

inline void
Coefficientsmcrad::stchsRadScaleCoeff(double scale, ColorRgbMutable *color, const StochasticRadiosityBasis *galerkinBasis) {
    for ( int i = 0; i < galerkinBasis->size; i++){ color[i].scale(scale);
    }
}

inline void
Coefficientsmcrad::stchsRadMltplCoeff(const ColorRgbMutable &color, ColorRgbMutable *coefficients, const StochasticRadiosityBasis *galerkinBasis) {
    ColorRgbMutable c = color;

    for ( int i = 0; i < galerkinBasis->size; i++){ coefficients[i].selfScalarProduct(c);
    }
}

#endif
