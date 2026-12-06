#ifndef __COEFFICIENTSMCRAD__
#define __COEFFICIENTSMCRAD__

#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/raycasting/stochasticRaytracing/Basismcrad.h"
#include "vsdk/toolkit/raycasting/stochasticRaytracing/StochasticRadiosityElement.h"

class Coefficientsmcrad final {
  private:
    static StochasticRadiosityBasis *actualBasis(const StochasticRadiosityElement *elem);

  public:
    static inline void stochasticRadiosityClearCoefficients(ColorRgb *c, const StochasticRadiosityBasis *galerkinBasis);

    static inline void stochasticRadiosityCopyCoefficients(ColorRgb *dst, const ColorRgb *src, const StochasticRadiosityBasis *galerkinBasis);

    static inline void stochasticRadiosityAddCoefficients(ColorRgb *dst, const ColorRgb *extra, const StochasticRadiosityBasis *galerkinBasis);

    static inline void stochasticRadiosityScaleCoefficients(double scale, ColorRgb *color, const StochasticRadiosityBasis *galerkinBasis);

    static inline void stochasticRadiosityMultiplyCoefficients(const ColorRgb &color, ColorRgb *coefficients, const StochasticRadiosityBasis *galerkinBasis);

    static void initCoefficients(StochasticRadiosityElement *elem);
    static void disposeCoefficients(StochasticRadiosityElement *elem);
    static void allocCoefficients(StochasticRadiosityElement *elem);
    static void reAllocCoefficients(StochasticRadiosityElement *elem);
};

inline void
Coefficientsmcrad::stochasticRadiosityClearCoefficients(ColorRgb *c, const StochasticRadiosityBasis *galerkinBasis) {
    for ( int i = 0; i < galerkinBasis->size; i++ ) {
        c[i] = ColorRgb(0.0, 0.0, 0.0);
    }
}

inline void
Coefficientsmcrad::stochasticRadiosityCopyCoefficients(ColorRgb *dst, const ColorRgb *src, const StochasticRadiosityBasis *galerkinBasis) {
    for ( int i = 0; i < galerkinBasis->size; i++ ) {
        dst[i] = src[i];
    }
}

inline void
Coefficientsmcrad::stochasticRadiosityAddCoefficients(ColorRgb *dst, const ColorRgb *extra, const StochasticRadiosityBasis *galerkinBasis) {
    for ( int i = 0; i < galerkinBasis->size; i++ ) {
        dst[i] = dst[i].add(extra[i]);
    }
}

inline void
Coefficientsmcrad::stochasticRadiosityScaleCoefficients(double scale, ColorRgb *color, const StochasticRadiosityBasis *galerkinBasis) {
    for ( int i = 0; i < galerkinBasis->size; i++ ) {
        color[i] = color[i].multiply(scale);
    }
}

inline void
Coefficientsmcrad::stochasticRadiosityMultiplyCoefficients(const ColorRgb &color, ColorRgb *coefficients, const StochasticRadiosityBasis *galerkinBasis) {
    ColorRgb c = color;

    for ( int i = 0; i < galerkinBasis->size; i++ ) {
        coefficients[i] = coefficients[i].multiply(c);
    }
}

#endif
