#ifndef __COLOR_RGB_MATH__
#define __COLOR_RGB_MATH__

#include "vsdk/toolkit/common/color/ColorRgb.h"

/**
Operations over contiguous arrays of colors (Galerkin basis coefficients).
Single-color arithmetic lives in ColorRgb.
*/
class ColorRgbMath {
  public:
    /// BORROW: `destRef`, `srcRef`: valid during the call; never deleted here.
    static void arrayCopy(ColorRgb *destRef, const ColorRgb *srcRef, int count);

    /// BORROW: `destRef`, `srcRef`: valid during the call; never deleted here.
    static void arrayAdd(ColorRgb *destRef, const ColorRgb *srcRef, int count);

    /// BORROW: `destRef`: valid during the call; never deleted here.
    static void arrayClear(ColorRgb *destRef, int count);
};

inline void
ColorRgbMath::arrayCopy(ColorRgb *destRef, const ColorRgb *srcRef, int count) {
    for ( int i = 0; i < count; i++ ) {
        destRef[i] = srcRef[i];
    }
}

inline void
ColorRgbMath::arrayAdd(ColorRgb *destRef, const ColorRgb *srcRef, int count) {
    for ( int i = 0; i < count; i++ ) {
        destRef[i] = destRef[i].add(srcRef[i]);
    }
}

inline void
ColorRgbMath::arrayClear(ColorRgb *destRef, int count) {
    for ( int i = 0; i < count; i++ ) {
        destRef[i] = ColorRgb(0.0, 0.0, 0.0);
    }
}

#endif
