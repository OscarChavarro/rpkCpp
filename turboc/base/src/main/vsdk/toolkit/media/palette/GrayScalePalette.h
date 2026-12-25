#ifndef __GRAY_SCALE_PALETTE__
#define __GRAY_SCALE_PALETTE__

#include "vsdk/toolkit/media/palette/RGBProceduralColorPalette.h"
class ColorRgb;

/**
Represents a linear scale gray palette.
*/
class GrayScalePalette : public RGBProceduralColorPalette {

public:
    static const Class CLASS;
    /// BORROW (return): address of `CLASS`; never deleted by the caller.
    virtual const Class *getClass() const;

    GrayScalePalette();
    virtual ~GrayScalePalette() {}

    int selectNearestIndexToRgb(const ColorRgb& c) const;
};

#endif
